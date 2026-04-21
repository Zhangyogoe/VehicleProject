#include "LidarComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "DrawDebugHelpers.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformFilemanager.h"
#include "Misc/Paths.h"
#include "Components/LineBatchComponent.h"
#include "Engine/Engine.h"
#include "Landscape.h"  // 添加头文件以判断 Landscape 类型

ULidarComponent::ULidarComponent() :
    bIsScanning(false),
    CurrentHorizontalAngle(0.0f)
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = true;

    LatestPointCloud.Empty();
}

void ULidarComponent::BeginPlay()
{
    Super::BeginPlay();

    if (GetOwner())
    {
        UE_LOG(LogTemp, Log, TEXT("LidarComponent attached to: %s"), *GetOwner()->GetName());
    }
}

void ULidarComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    // === 取消世界中的绿色点云显示（仅保留右下角小地图） ===
    // 以下代码已注释，不再绘制 Debug 点
    /*
    if (LidarConfig.bVisualizePoints && ProcessedPointCloud.Num() > 0)
    {
        for (const FVector& Point : ProcessedPointCloud)
        {
            DrawDebugPoint(GetWorld(), Point, 3.0f, LidarConfig.PointColor, false, 0.0f);
        }
    }
    */
}

void ULidarComponent::StartScanning()
{
    if (bIsScanning) return;

    bIsScanning = true;
    PointCloudData.Empty();
    ProcessedPointCloud.Empty();
    LatestPointCloud.Empty();
    CurrentHorizontalAngle = 0.0f;

    float ScanInterval = 1.0f / LidarConfig.ScanFrequency;
    GetWorld()->GetTimerManager().SetTimer(
        ScanTimerHandle,
        this,
        &ULidarComponent::ScanTimerCallback,
        ScanInterval,
        true
    );

    PerformScan();

    UE_LOG(LogTemp, Log, TEXT("Lidar scanning started. Frequency: %f Hz"), LidarConfig.ScanFrequency);
}

void ULidarComponent::StopScanning()
{
    if (!bIsScanning) return;

    bIsScanning = false;
    GetWorld()->GetTimerManager().ClearTimer(ScanTimerHandle);

    UE_LOG(LogTemp, Log, TEXT("Lidar scanning stopped. Total points captured: %d"), PointCloudData.Num());
}

void ULidarComponent::ScanTimerCallback()
{
    PerformScan();
}

FVector ULidarComponent::CalculateRayDirection(float HorizontalAngle, float VerticalAngle) const
{
    float HorizontalRad = FMath::DegreesToRadians(HorizontalAngle);
    float VerticalRad = FMath::DegreesToRadians(VerticalAngle);

    float CosVertical = FMath::Cos(VerticalRad);
    float SinVertical = FMath::Sin(VerticalRad);
    float CosHorizontal = FMath::Cos(HorizontalRad);
    float SinHorizontal = FMath::Sin(HorizontalRad);

    FVector Direction(
        CosVertical * CosHorizontal,
        CosVertical * SinHorizontal,
        SinVertical
    );

    return GetComponentRotation().RotateVector(Direction);
}

void ULidarComponent::PerformScan()
{
    if (!bIsScanning) return;

    PointCloudData.Empty();
    ProcessedPointCloud.Empty();

    float VerticalStep = LidarConfig.VerticalFOV / (LidarConfig.Channels - 1);
    float StartVerticalAngle = -LidarConfig.VerticalFOV / 2.0f;

    int32 HorizontalSteps = FMath::RoundToInt(360.0f / LidarConfig.HorizontalResolution);
    if (HorizontalSteps <= 0) HorizontalSteps = 1;

    int32 HitCount = 0;

    for (int32 i = 0; i < HorizontalSteps; i++)
    {
        float HorizontalAngle = CurrentHorizontalAngle + i * LidarConfig.HorizontalResolution;

        for (int32 j = 0; j < LidarConfig.Channels; j++)
        {
            float VerticalAngle = StartVerticalAngle + j * VerticalStep;

            FVector RayDirection = CalculateRayDirection(HorizontalAngle, VerticalAngle);
            FVector StartLocation = GetComponentLocation();
            FVector EndLocation = StartLocation + RayDirection * LidarConfig.MaxRange;

            FHitResult HitResult;
            FCollisionQueryParams QueryParams;
            QueryParams.bTraceComplex = true;
            QueryParams.bReturnPhysicalMaterial = false;
            QueryParams.AddIgnoredActor(GetOwner());

            bool bHit = GetWorld()->LineTraceSingleByChannel(
                HitResult,
                StartLocation,
                EndLocation,
                ECC_WorldStatic,
                QueryParams
            );

            FLidarPoint Point;
            Point.Location = StartLocation;
            Point.HitLocation = bHit ? HitResult.Location : EndLocation;
            Point.Distance = bHit ? HitResult.Distance : LidarConfig.MaxRange;
            Point.bHit = bHit;

            PointCloudData.Add(Point);

            // 过滤地面点
            if (bHit && Point.Distance > 0.1f)
            {
                AActor* HitActor = HitResult.GetActor();
                if (HitActor)
                {
                    if (HitActor->IsA<ALandscape>() || HitActor->ActorHasTag(TEXT("Ground")))
                    {
                        continue;
                    }
                }
                ProcessedPointCloud.Add(Point.HitLocation);
                HitCount++;
            }
        }
    }

    LatestPointCloud = ProcessedPointCloud;

    CurrentHorizontalAngle += 10.0f;
    if (CurrentHorizontalAngle >= 360.0f)
    {
        CurrentHorizontalAngle -= 360.0f;
    }

    UE_LOG(LogTemp, Log, TEXT("Lidar scan completed. Total rays: %d, Hit points: %d (after ground filter), LatestPointCloud: %d"),
        PointCloudData.Num(), HitCount, LatestPointCloud.Num());

    UE_LOG(LogTemp, Log, TEXT("Lidar Component: IsActive=%s, IsComponentTickEnabled=%s"),
        IsActive() ? TEXT("Yes") : TEXT("No"),
        IsComponentTickEnabled() ? TEXT("Yes") : TEXT("No"));
}

void ULidarComponent::SavePointCloudToFile(const FString& Filename)
{
    if (PointCloudData.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("No point cloud data to save."));
        return;
    }

    FString DirectoryPath = FPaths::ProjectSavedDir() + TEXT("PointClouds/");

    IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
    if (!PlatformFile.DirectoryExists(*DirectoryPath))
    {
        PlatformFile.CreateDirectory(*DirectoryPath);
    }

    FString FilePath = DirectoryPath + Filename;
    if (!FilePath.EndsWith(TEXT(".csv")))
    {
        FilePath += TEXT(".csv");
    }

    TArray<FString> Lines;
    Lines.Add(TEXT("X,Y,Z,Distance,Hit,SourceX,SourceY,SourceZ"));

    for (const FLidarPoint& Point : PointCloudData)
    {
        FString Line = FString::Printf(TEXT("%f,%f,%f,%f,%d,%f,%f,%f"),
            Point.HitLocation.X,
            Point.HitLocation.Y,
            Point.HitLocation.Z,
            Point.Distance,
            Point.bHit ? 1 : 0,
            Point.Location.X,
            Point.Location.Y,
            Point.Location.Z
        );
        Lines.Add(Line);
    }

    if (FFileHelper::SaveStringArrayToFile(Lines, *FilePath))
    {
        UE_LOG(LogTemp, Log, TEXT("Point cloud saved to: %s (Points: %d)"), *FilePath, PointCloudData.Num());
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to save point cloud to: %s"), *FilePath);
    }
}

void ULidarComponent::ForceScan()
{
    if (bIsScanning)
    {
        PerformScan();
        UE_LOG(LogTemp, Log, TEXT("Lidar forced scan complete. Points: %d"), LatestPointCloud.Num());
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("Cannot force scan: Lidar is not scanning"));
    }
}