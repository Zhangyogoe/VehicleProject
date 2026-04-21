#include "PointCloudHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "PointCloudManager.h"
#include "MiniMapCapture.h"
#include "Landscape.h"

APointCloudHUD::APointCloudHUD()
{
    PrimaryActorTick.bCanEverTick = true;

    LidarMiniMapScreenPercent = FVector2D(0.85f, 0.75f);
    LidarMiniMapSize = 300.0f;
    LidarRadarRangeMeters = 30.0f;
    LidarPointDrawSize = 2.0f;
    bShowLidarBackground = true;
    bEnable3DView = true;
    ViewPitch = -35.0f;
    ViewYaw = -45.0f;

    bShowStaticMiniMap = true;
    StaticMiniMapScreenPercent = FVector2D(0.1f, 0.8f);
    StaticMiniMapSize = 300.0f;
    bUseLandscapeAsWorldBounds = true;
    bUsePlayerStartAsCenter = true;
    StaticMapWorldCenter = FVector::ZeroVector;
    StaticMapWorldSize = 1000.0f;
    StaticObstacleColor = FLinearColor(0.8f, 0.5f, 0.2f);
    StaticPlayerColor = FLinearColor(0.2f, 1.0f, 0.2f);
}

void APointCloudHUD::BeginPlay()
{
    Super::BeginPlay();

    APlayerController* PC = GetOwningPlayerController();
    if (PC)
    {
        PlayerVehicle = PC->GetPawn();
        if (PlayerVehicle)
            PlayerStartLocation = PlayerVehicle->GetActorLocation();
    }

    if (!PointCloudManager) FindAndSetPointCloudManager();

    // 自动收集带有 "Obstacle" 标签的障碍物（仅用于调试）
    TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName("Obstacle"), FoundActors);
    StaticObstacles.Append(FoundActors);
    UE_LOG(LogTemp, Log, TEXT("Collected %d obstacles with tag 'Obstacle'"), StaticObstacles.Num());

    // 计算地图中心点和范围
    FVector MapCenter = StaticMapWorldCenter;
    float MapSize = StaticMapWorldSize;

    if (bUseLandscapeAsWorldBounds)
    {
        CalculateLandscapeBounds(MapCenter, MapSize);
        UE_LOG(LogTemp, Log, TEXT("Landscape bounds: Center=(%.2f, %.2f, %.2f), Size=%.2fm"),
            MapCenter.X, MapCenter.Y, MapCenter.Z, MapSize);
    }

    if (bUsePlayerStartAsCenter)
    {
        MapCenter = PlayerStartLocation;
        UE_LOG(LogTemp, Log, TEXT("Using player start as center: (%.2f, %.2f, %.2f)"),
            MapCenter.X, MapCenter.Y, MapCenter.Z);
    }

    // 查找或创建 MiniMapCapture
    TArray<AActor*> FoundCaptures;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AMiniMapCapture::StaticClass(), FoundCaptures);
    if (FoundCaptures.Num() > 0)
    {
        MiniMapCapture = Cast<AMiniMapCapture>(FoundCaptures[0]);
        if (MiniMapCapture)
        {
            UE_LOG(LogTemp, Log, TEXT("Found existing MiniMapCapture, reinitializing..."));
            MiniMapCapture->InitializeCapture(MapCenter, MapSize);
        }
    }
    else
    {
        FActorSpawnParameters SpawnParams;
        SpawnParams.Name = TEXT("MiniMapCapture");
        MiniMapCapture = GetWorld()->SpawnActor<AMiniMapCapture>(AMiniMapCapture::StaticClass(), SpawnParams);
        if (MiniMapCapture)
        {
            UE_LOG(LogTemp, Log, TEXT("Created new MiniMapCapture"));
            MiniMapCapture->InitializeCapture(MapCenter, MapSize);
        }
    }

    // 输出障碍物范围检查（可选）
    if (MiniMapCapture)
    {
        FVector Center = MiniMapCapture->GetWorldCenter();
        float Size = MiniMapCapture->GetWorldSize();
        float Half = Size * 0.5f;
        for (AActor* Obj : StaticObstacles)
        {
            if (Obj)
            {
                FVector Rel = Obj->GetActorLocation() - Center;
                bool bInRange = (FMath::Abs(Rel.X) <= Half && FMath::Abs(Rel.Y) <= Half);
                UE_LOG(LogTemp, Log, TEXT("Obstacle '%s' relative (%.2f, %.2f), HalfSize=%.2f -> %s"),
                    *Obj->GetName(), Rel.X, Rel.Y, Half, bInRange ? TEXT("IN RANGE") : TEXT("OUT OF RANGE"));
            }
        }
    }
}

void APointCloudHUD::SetPointCloudManager(APointCloudManager* Manager)
{
    PointCloudManager = Manager;
}

bool APointCloudHUD::FindAndSetPointCloudManager()
{
    TArray<AActor*> FoundManagers;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), APointCloudManager::StaticClass(), FoundManagers);
    if (FoundManagers.Num() > 0)
    {
        PointCloudManager = Cast<APointCloudManager>(FoundManagers[0]);
        return true;
    }
    return false;
}

void APointCloudHUD::DrawHUD()
{
    Super::DrawHUD();

    if (!PlayerVehicle) return;

    // 激光雷达小地图（右下角）
    if (PointCloudManager)
    {
        float LidarCenterX = Canvas->ClipX * LidarMiniMapScreenPercent.X;
        float LidarCenterY = Canvas->ClipY * LidarMiniMapScreenPercent.Y;
        float Scale = (LidarMiniMapSize / 2.0f) / LidarRadarRangeMeters;
        if (bEnable3DView) Scale *= 0.7f;
        DrawLidarPoints3D(LidarCenterX, LidarCenterY, Scale);
    }

    // 静态小地图（左下角）
    if (bShowStaticMiniMap && MiniMapCapture)
    {
        float MapLeftX = Canvas->ClipX * StaticMiniMapScreenPercent.X;
        float MapBottomY = Canvas->ClipY * StaticMiniMapScreenPercent.Y;
        DrawStaticMiniMapWithCapture(MapLeftX, MapBottomY, StaticMiniMapSize);
    }
}

void APointCloudHUD::DrawLidarPoints3D(float CenterX, float CenterY, float ScalePixelsPerMeter)
{
    const TArray<FVector>& Points = PointCloudManager->GetHUDDisplayPoints();
    FTransform VehicleTransform = PlayerVehicle->GetActorTransform();
    float MaxRangeCm = LidarRadarRangeMeters * 100.0f;
    FRotator ViewRot(ViewPitch, ViewYaw, 0.0f);

    if (bShowLidarBackground)
        Draw3DRadarBackground(CenterX, CenterY, LidarMiniMapSize / 2.0f);
    Draw3DVehicle(CenterX, CenterY, ScalePixelsPerMeter, ViewRot);

    if (Points.Num() == 0) return;

    for (const FVector& WorldPoint : Points)
    {
        FVector LocalPoint = VehicleTransform.InverseTransformPosition(WorldPoint);
        if (LocalPoint.Size2D() > MaxRangeCm) continue;
        FVector ViewSpacePoint = ViewRot.UnrotateVector(LocalPoint);
        float ViewY_m = ViewSpacePoint.Y / 100.0f;
        float ViewZ_m = ViewSpacePoint.Z / 100.0f;
        float DrawX = CenterX + (ViewY_m * ScalePixelsPerMeter);
        float DrawY = CenterY - (ViewZ_m * ScalePixelsPerMeter);
        float DepthAlpha = FMath::Clamp(1.0f - (ViewSpacePoint.X / 3000.0f), 0.4f, 1.0f);
        float HeightRatio = FMath::Clamp((LocalPoint.Z + 200.0f) / 400.0f, 0.0f, 1.0f);
        FLinearColor PointColor = FMath::Lerp(FLinearColor(0, 0.5, 0, DepthAlpha), FLinearColor(0, 1, 0, DepthAlpha), HeightRatio);
        DrawRect(PointColor, DrawX - LidarPointDrawSize / 2, DrawY - LidarPointDrawSize / 2, LidarPointDrawSize, LidarPointDrawSize);
    }
}

void APointCloudHUD::Draw3DRadarBackground(float CenterX, float CenterY, float Radius)
{
    DrawRect(FLinearColor(0, 0, 0, 0.3f), CenterX - Radius, CenterY - Radius, Radius * 2, Radius * 2);
    DrawText(TEXT("LIDAR 3D"), FLinearColor::Green, CenterX - 30, CenterY - Radius + 10);
}

void APointCloudHUD::Draw3DVehicle(float CenterX, float CenterY, float Scale, const FRotator& ViewRot)
{
    TArray<FVector> Verts;
    Verts.Add(FVector(300, 0, 0));
    Verts.Add(FVector(-100, -150, 0));
    Verts.Add(FVector(-100, 150, 0));
    Verts.Add(FVector(-100, 0, 100));

    auto Project = [&](FVector P) -> FVector2D {
        FVector Rotated = ViewRot.UnrotateVector(P);
        return FVector2D(
            CenterX + (Rotated.Y / 100.0f * Scale),
            CenterY - (Rotated.Z / 100.0f * Scale)
        );
        };

    FVector2D P_Tip = Project(Verts[0]);
    FVector2D P_RL = Project(Verts[1]);
    FVector2D P_RR = Project(Verts[2]);
    FVector2D P_Top = Project(Verts[3]);

    DrawLine(P_Tip.X, P_Tip.Y, P_RL.X, P_RL.Y, FLinearColor::White);
    DrawLine(P_Tip.X, P_Tip.Y, P_RR.X, P_RR.Y, FLinearColor::White);
    DrawLine(P_RL.X, P_RL.Y, P_RR.X, P_RR.Y, FLinearColor::White);
    DrawLine(P_Tip.X, P_Tip.Y, P_Top.X, P_Top.Y, FLinearColor::White);
    DrawLine(P_RL.X, P_RL.Y, P_Top.X, P_Top.Y, FLinearColor::White);
    DrawLine(P_RR.X, P_RR.Y, P_Top.X, P_Top.Y, FLinearColor::White);

    FVector2D Origin = Project(FVector::ZeroVector);
    FVector2D AxisX = Project(FVector(200, 0, 0));
    FVector2D AxisY = Project(FVector(0, 200, 0));
    FVector2D AxisZ = Project(FVector(0, 0, 200));

    DrawLine(Origin.X, Origin.Y, AxisX.X, AxisX.Y, FLinearColor::Red);
    DrawLine(Origin.X, Origin.Y, AxisY.X, AxisY.Y, FLinearColor::Green);
    DrawLine(Origin.X, Origin.Y, AxisZ.X, AxisZ.Y, FLinearColor::Blue);
}

// ==================== 最终版静态小地图（移除绿色光标） ====================
void APointCloudHUD::DrawStaticMiniMapWithCapture(float ScreenLeftX, float ScreenBottomY, float MapPixels)
{
    UTextureRenderTarget2D* RT = MiniMapCapture ? MiniMapCapture->GetRenderTarget() : nullptr;
    UE_LOG(LogTemp, Log, TEXT("DrawStaticMiniMapWithCapture: RT=%p, Resource=%p"), RT, RT ? RT->GetResource() : nullptr);

    // 绘制主图纹理（使用不透明混合）
    if (RT && RT->GetResource())
    {
        FCanvasTileItem TileItem(FVector2D(ScreenLeftX, ScreenBottomY - MapPixels),
            RT->GetResource(),
            FVector2D(MapPixels, MapPixels),
            FLinearColor::White);
        TileItem.BlendMode = SE_BLEND_Opaque;
        Canvas->DrawItem(TileItem);
    }
    else
    {
        DrawRect(FLinearColor(0, 0, 0, 0.4f), ScreenLeftX, ScreenBottomY - MapPixels, MapPixels, MapPixels);
    }

    // 绘制边框
    DrawRect(FLinearColor::White, ScreenLeftX, ScreenBottomY - MapPixels, MapPixels, 1);
    DrawRect(FLinearColor::White, ScreenLeftX, ScreenBottomY, MapPixels, 1);
    DrawRect(FLinearColor::White, ScreenLeftX, ScreenBottomY - MapPixels, 1, MapPixels);
    DrawRect(FLinearColor::White, ScreenLeftX + MapPixels - 1, ScreenBottomY - MapPixels, 1, MapPixels);

    // 【移除绿色光标】不再绘制玩家三角形

    DrawText(TEXT("Global Map"), FLinearColor::White, ScreenLeftX + 5, ScreenBottomY - MapPixels + 5);
}

FVector2D APointCloudHUD::WorldToStaticMap(const FVector& WorldPos) const
{
    if (!MiniMapCapture) return FVector2D::ZeroVector;

    FVector MapCenter = MiniMapCapture->GetWorldCenter();
    float MapSize = MiniMapCapture->GetWorldSize();

    FVector Relative = WorldPos - MapCenter;
    float HalfSize = MapSize * 0.5f;
    float X = (Relative.X + HalfSize) / MapSize * StaticMiniMapSize;
    float Y = (Relative.Y + HalfSize) / MapSize * StaticMiniMapSize;
    X = FMath::Clamp(X, 0.0f, StaticMiniMapSize);
    Y = FMath::Clamp(Y, 0.0f, StaticMiniMapSize);
    return FVector2D(X, Y);
}

void APointCloudHUD::CalculateLandscapeBounds(FVector& OutCenter, float& OutSize)
{
    TArray<AActor*> Landscapes;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ALandscape::StaticClass(), Landscapes);

    if (Landscapes.Num() == 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("No Landscape found, using default bounds."));
        OutCenter = StaticMapWorldCenter;
        OutSize = StaticMapWorldSize;
        return;
    }

    ALandscape* Landscape = Cast<ALandscape>(Landscapes[0]);
    if (!Landscape)
    {
        OutCenter = StaticMapWorldCenter;
        OutSize = StaticMapWorldSize;
        return;
    }

    UPrimitiveComponent* RootComp = Cast<UPrimitiveComponent>(Landscape->GetRootComponent());
    if (RootComp)
    {
        FBoxSphereBounds Bounds = RootComp->Bounds;
        FVector Min = Bounds.Origin - Bounds.BoxExtent;
        FVector Max = Bounds.Origin + Bounds.BoxExtent;
        OutCenter = (Min + Max) * 0.5f;
        OutCenter.Z = 0.0f;
        OutSize = FMath::Max(Max.X - Min.X, Max.Y - Min.Y);
        UE_LOG(LogTemp, Log, TEXT("Calculated Landscape bounds: Center=(%.2f, %.2f, %.2f), Size=%.2fm"),
            OutCenter.X, OutCenter.Y, OutCenter.Z, OutSize);
    }
    else
    {
        OutCenter = StaticMapWorldCenter;
        OutSize = StaticMapWorldSize;
    }
}