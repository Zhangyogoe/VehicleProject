#include "PointCloudManager.h"
#include "LidarComponent.h"
#include "PointCloudVisualizer.h"
#include "TimerManager.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformFilemanager.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "DrawDebugHelpers.h"

APointCloudManager::APointCloudManager() :
    PointCloudVisualizer(nullptr),
    bIsCollecting(false),
    SaveCounter(0)
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = false;
}

void APointCloudManager::BeginPlay()
{
    Super::BeginPlay();

    CreatePointCloudVisualizer();

    if (UpdateFrequency > 0.0f)
    {
        float UpdateInterval = 1.0f / UpdateFrequency;
        GetWorld()->GetTimerManager().SetTimer(
            UpdateTimerHandle,
            this,
            &APointCloudManager::UpdateTimerCallback,
            UpdateInterval,
            true,
            0.5f
        );

        UE_LOG(LogTemp, Log, TEXT("PointCloudManager initialized. Update freq: %f Hz (save interval: %.3f sec)"),
            UpdateFrequency, UpdateInterval);
    }

    LastUpdateLocation = GetActorLocation();

    if (bAutoCollectOnBegin)
    {
        bIsCollecting = true;
    }
}

void APointCloudManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    Super::EndPlay(EndPlayReason);

    if (bAutoSaveOnEnd && AccumulatedPoints.Num() > 0)
    {
        SavePointCloudToFile();  // 自动生成文件名
    }
}

void APointCloudManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void APointCloudManager::RegisterLidar(ULidarComponent* Lidar)
{
    if (Lidar && !RegisteredLidars.Contains(Lidar))
    {
        RegisteredLidars.Add(Lidar);
        UE_LOG(LogTemp, Log, TEXT("Lidar registered: %s"), *Lidar->GetName());
    }
}

void APointCloudManager::UnregisterLidar(ULidarComponent* Lidar)
{
    if (Lidar)
    {
        RegisteredLidars.Remove(Lidar);
    }
}

void APointCloudManager::SetPointCloudVisualizer(APointCloudVisualizer* Visualizer)
{
    PointCloudVisualizer = Visualizer;
}

void APointCloudManager::UpdateTimerCallback()
{
    if (!bIsCollecting) return;

    // 1. 获取并融合所有雷达的新数据
    TArray<FVector> NewPoints = FuseAllPointClouds();

    // 2. 根据策略累积点云
    ManagePointCloudAccumulation(NewPoints);

    // 3. 更新场景中的3D可视化（仅当启用时）
    if (bEnable3DVisualization && PointCloudVisualizer)
    {
        UpdatePointCloud();
    }

    // 4. 更新HUD数据（不影响场景显示）
    if (bEnableHUDDisplay)
    {
        UpdateHUDDisplayData();
    }

    // 5. 保存点云（如果启用）
    if (bSaveOnEachUpdate && AccumulatedPoints.Num() > 0)
    {
        SavePointCloudToFile();  // 自动生成文件名
        UE_LOG(LogTemp, Verbose, TEXT("Auto-save triggered (%.3fs interval)"), 1.0f / UpdateFrequency);
    }
}

TArray<FVector> APointCloudManager::FuseAllPointClouds()
{
    TArray<FVector> AllPoints;
    for (ULidarComponent* Lidar : RegisteredLidars)
    {
        if (Lidar)
        {
            AllPoints.Append(Lidar->GetProcessedPointCloud());
        }
    }
    return AllPoints;
}

void APointCloudManager::ManagePointCloudAccumulation(const TArray<FVector>& NewPoints)
{
    if (NewPoints.Num() == 0) return;

    if (AccumulationMode == EPointCloudAccumulationMode::None)
    {
        AccumulatedPoints = NewPoints;
    }
    else
    {
        AccumulatedPoints.Append(NewPoints);

        // 简单的环形缓冲区，防止无限增长
        int32 MaxPoints = 20000;
        if (AccumulatedPoints.Num() > MaxPoints)
        {
            int32 PointsToRemove = AccumulatedPoints.Num() - MaxPoints;
            AccumulatedPoints.RemoveAt(0, PointsToRemove);
        }
    }
}

void APointCloudManager::UpdatePointCloud()
{
    if (PointCloudVisualizer)
    {
        PointCloudVisualizer->SetPointData(AccumulatedPoints);
        PointCloudVisualizer->UpdateInstancedMesh();
    }
}

void APointCloudManager::UpdateHUDDisplayData()
{
    HUDDisplayPoints.Empty();

    if (AccumulatedPoints.Num() == 0) return;

    if (AccumulatedPoints.Num() <= HUDMaxPoints)
    {
        HUDDisplayPoints = AccumulatedPoints;
    }
    else
    {
        float Step = (float)AccumulatedPoints.Num() / (float)HUDMaxPoints;
        for (float i = 0; i < AccumulatedPoints.Num(); i += Step)
        {
            int32 Index = FMath::FloorToInt(i);
            if (AccumulatedPoints.IsValidIndex(Index))
            {
                HUDDisplayPoints.Add(AccumulatedPoints[Index]);
            }
        }
    }
}

void APointCloudManager::ClearPointCloud()
{
    AccumulatedPoints.Empty();
    HUDDisplayPoints.Empty();
    if (PointCloudVisualizer)
    {
        PointCloudVisualizer->ClearPoints();
    }
}

void APointCloudManager::CreatePointCloudVisualizer()
{
    // 仅在需要3D可视化时才创建，否则可以留空
    if (!bEnable3DVisualization)
    {
        PointCloudVisualizer = nullptr;
        return;
    }

    if (!PointCloudVisualizer)
    {
        TArray<AActor*> FoundVisualizers;
        UGameplayStatics::GetAllActorsOfClass(GetWorld(), APointCloudVisualizer::StaticClass(), FoundVisualizers);
        if (FoundVisualizers.Num() > 0)
        {
            PointCloudVisualizer = Cast<APointCloudVisualizer>(FoundVisualizers[0]);
        }
        else
        {
            FActorSpawnParameters SpawnParams;
            SpawnParams.Name = TEXT("PointCloudVisualizer");
            PointCloudVisualizer = GetWorld()->SpawnActor<APointCloudVisualizer>(APointCloudVisualizer::StaticClass(), SpawnParams);
            if (PointCloudVisualizer)
            {
                UE_LOG(LogTemp, Log, TEXT("PointCloudVisualizer created automatically."));
            }
        }
    }
}

void APointCloudManager::SavePointCloudToFile(FString Filename)
{
    if (AccumulatedPoints.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("No point cloud data to save."));
        return;
    }

    // 创建保存目录
    FString DirectoryPath = FPaths::ProjectSavedDir() + TEXT("PointClouds/");
    IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
    if (!PlatformFile.DirectoryExists(*DirectoryPath))
    {
        PlatformFile.CreateDirectory(*DirectoryPath);
    }

    // 生成文件名
    if (Filename.IsEmpty())
    {
        if (bUseAutoIncrementFilename)
        {
            SaveCounter++;
            Filename = FString::Printf(TEXT("PointCloud_%06d"), SaveCounter);
        }
        else
        {
            FDateTime Now = FDateTime::Now();
            Filename = FString::Printf(TEXT("PointCloud_%s"), *Now.ToString(TEXT("%Y%m%d_%H%M%S_%f")));
        }
    }

    // 确保扩展名正确
    FString FilePath = DirectoryPath + Filename;
    if (!FilePath.EndsWith(TEXT(".xyz")) && !FilePath.EndsWith(TEXT(".ply")))
    {
        if (SaveFileFormat.Equals(TEXT("ply"), ESearchCase::IgnoreCase))
            FilePath += TEXT(".ply");
        else
            FilePath += TEXT(".xyz");
    }

    bool bSuccess = false;
    if (FilePath.EndsWith(TEXT(".xyz")))
    {
        bSuccess = WriteXYZFile(FilePath, AccumulatedPoints);
    }
    else if (FilePath.EndsWith(TEXT(".ply")))
    {
        bSuccess = WritePLYFile(FilePath, AccumulatedPoints);
    }

    if (bSuccess)
    {
        UE_LOG(LogTemp, Log, TEXT("Point cloud saved to: %s (Points: %d)"), *FilePath, AccumulatedPoints.Num());
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to save point cloud to: %s"), *FilePath);
    }
}

bool APointCloudManager::WriteXYZFile(const FString& FilePath, const TArray<FVector>& Points)
{
    TArray<FString> Lines;
    Lines.Reserve(Points.Num());

    for (const FVector& Point : Points)
    {
        FString Line = FString::Printf(TEXT("%f %f %f"), Point.X, Point.Y, Point.Z);
        Lines.Add(Line);
    }

    return FFileHelper::SaveStringArrayToFile(Lines, *FilePath);
}

bool APointCloudManager::WritePLYFile(const FString& FilePath, const TArray<FVector>& Points)
{
    TArray<FString> Lines;
    Lines.Add(TEXT("ply"));
    Lines.Add(TEXT("format ascii 1.0"));
    Lines.Add(FString::Printf(TEXT("element vertex %d"), Points.Num()));
    Lines.Add(TEXT("property float x"));
    Lines.Add(TEXT("property float y"));
    Lines.Add(TEXT("property float z"));
    Lines.Add(TEXT("end_header"));

    for (const FVector& Point : Points)
    {
        FString Line = FString::Printf(TEXT("%f %f %f"), Point.X, Point.Y, Point.Z);
        Lines.Add(Line);
    }

    return FFileHelper::SaveStringArrayToFile(Lines, *FilePath);
}

TArray<FVector> APointCloudManager::DownsamplePointCloud(const TArray<FVector>& Points)
{
    return Points; // 可留空，后续按需实现
}

void APointCloudManager::ForceUpdatePointCloud()
{
    UpdateTimerCallback();
}