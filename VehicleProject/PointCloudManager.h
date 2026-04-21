#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PointCloudManager.generated.h"

// 前向声明
class ULidarComponent;
class APointCloudVisualizer;

UENUM(BlueprintType)
enum class EPointCloudAccumulationMode : uint8
{
    None        UMETA(DisplayName = "No Accumulation"),
    FixedFrames UMETA(DisplayName = "Fixed Frames"),
    DistanceBased UMETA(DisplayName = "Distance Based"),
    TimeBased   UMETA(DisplayName = "Time Based")
};

UCLASS(Blueprintable)
class VEHICLEPROJECT_API APointCloudManager : public AActor
{
    GENERATED_BODY()

public:
    APointCloudManager();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void Tick(float DeltaTime) override;

public:
    // 注册/注销激光雷达
    UFUNCTION(BlueprintCallable, Category = "Point Cloud Manager")
    void RegisterLidar(ULidarComponent* Lidar);
    UFUNCTION(BlueprintCallable, Category = "Point Cloud Manager")
    void UnregisterLidar(ULidarComponent* Lidar);

    // 设置点云可视化器
    UFUNCTION(BlueprintCallable, Category = "Point Cloud Manager")
    void SetPointCloudVisualizer(APointCloudVisualizer* Visualizer);

    // 清空点云
    UFUNCTION(BlueprintCallable, Category = "Point Cloud Manager")
    void ClearPointCloud();

    // 保存点云到文件（自动生成文件名）
    UFUNCTION(BlueprintCallable, Category = "Point Cloud Manager")
    void SavePointCloudToFile(FString Filename = "");

    // 获取HUD显示的点云
    const TArray<FVector>& GetHUDDisplayPoints() const { return HUDDisplayPoints; }

    // 配置参数
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager")
    EPointCloudAccumulationMode AccumulationMode = EPointCloudAccumulationMode::FixedFrames;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager")
    int32 MaxAccumulationFrames = 10;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager")
    float MinDistanceUpdate = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager")
    float UpdateFrequency = 0.1f;   // 10 Hz = 每秒更新10次，即每0.1秒保存一次

    // HUD 设置
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager|HUD")
    int32 HUDMaxPoints = 2000;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager|HUD")
    bool bEnableHUDDisplay = true;

    // 3D 可视化设置（场景中显示点云）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager|Visualization")
    bool bEnable3DVisualization = false;   // 默认关闭，不在场景中显示点云

    // 保存设置
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager|Save")
    bool bAutoSaveOnEnd = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager|Save")
    bool bSaveOnEachUpdate = true;          // 默认开启，每帧（每秒10次）保存

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager|Save")
    bool bUseAutoIncrementFilename = true;  // 自动递增序号

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager|Save")
    FString SaveFileFormat = "xyz";         // "xyz" 或 "ply"

    // 调试
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager|Debug")
    bool bShowDebugInfo = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Point Cloud Manager|Debug")
    bool bAutoCollectOnBegin = true;

private:
    void UpdatePointCloud();
    void UpdateTimerCallback();
    TArray<FVector> FuseAllPointClouds();
    TArray<FVector> DownsamplePointCloud(const TArray<FVector>& Points);
    void ManagePointCloudAccumulation(const TArray<FVector>& NewPoints);
    void CreatePointCloudVisualizer();
    void UpdateHUDDisplayData();
    void ForceUpdatePointCloud();

    bool WriteXYZFile(const FString& FilePath, const TArray<FVector>& Points);
    bool WritePLYFile(const FString& FilePath, const TArray<FVector>& Points);

    TArray<ULidarComponent*> RegisteredLidars;
    UPROPERTY()
    APointCloudVisualizer* PointCloudVisualizer;

    TArray<FVector> AccumulatedPoints;
    TArray<FVector> HUDDisplayPoints;

    bool bIsCollecting;
    FTimerHandle UpdateTimerHandle;
    FVector LastUpdateLocation;
    int32 SaveCounter;
};