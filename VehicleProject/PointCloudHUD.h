#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PointCloudManager.h"
#include "PointCloudHUD.generated.h"

class AMiniMapCapture;

UCLASS()
class VEHICLEPROJECT_API APointCloudHUD : public AHUD
{
    GENERATED_BODY()

public:
    APointCloudHUD();

protected:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;

public:
    UFUNCTION(BlueprintCallable, Category = "PointCloud HUD")
    void SetPointCloudManager(APointCloudManager* Manager);

    UFUNCTION(BlueprintCallable, Category = "PointCloud HUD")
    bool FindAndSetPointCloudManager();

    /* --- º§π‚¿◊¥Ô–°µÿÕº≈‰÷√ (”“œ¬Ω«) --- */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar MiniMap")
    FVector2D LidarMiniMapScreenPercent;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar MiniMap")
    float LidarMiniMapSize;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar MiniMap")
    float LidarRadarRangeMeters;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar MiniMap")
    float LidarPointDrawSize;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar MiniMap")
    bool bShowLidarBackground;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar MiniMap")
    bool bEnable3DView;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar MiniMap")
    float ViewPitch;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar MiniMap")
    float ViewYaw;

    /* --- æ≤Ã¨–°µÿÕº≈‰÷√ (◊Ûœ¬Ω«) --- */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Static MiniMap")
    bool bShowStaticMiniMap;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Static MiniMap")
    FVector2D StaticMiniMapScreenPercent;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Static MiniMap")
    float StaticMiniMapSize;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Static MiniMap")
    bool bUseLandscapeAsWorldBounds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Static MiniMap")
    bool bUsePlayerStartAsCenter;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Static MiniMap")
    FVector StaticMapWorldCenter;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Static MiniMap")
    float StaticMapWorldSize;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Static MiniMap")
    FLinearColor StaticObstacleColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Static MiniMap")
    FLinearColor StaticPlayerColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Static MiniMap")
    TArray<AActor*> StaticObstacles;

private:
    UPROPERTY()
    APointCloudManager* PointCloudManager;

    UPROPERTY()
    APawn* PlayerVehicle;

    FVector PlayerStartLocation;

    UPROPERTY()
    AMiniMapCapture* MiniMapCapture;

    void DrawLidarPoints3D(float CenterX, float CenterY, float ScalePixelsPerMeter);
    void Draw3DRadarBackground(float CenterX, float CenterY, float Radius);
    void Draw3DVehicle(float CenterX, float CenterY, float Scale, const FRotator& ViewRot);
    void DrawStaticMiniMapWithCapture(float ScreenLeftX, float ScreenBottomY, float MapPixels);
    FVector2D WorldToStaticMap(const FVector& WorldPos) const;
    void CalculateLandscapeBounds(FVector& OutCenter, float& OutSize);
};