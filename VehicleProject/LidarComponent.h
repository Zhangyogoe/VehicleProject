#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/EngineTypes.h"
#include "LidarComponent.generated.h"

// 点云数据结构
USTRUCT(BlueprintType)
struct FLidarPoint
{
    GENERATED_BODY()

    UPROPERTY()
    FVector Location;

    UPROPERTY()
    FVector HitLocation;

    UPROPERTY()
    float Distance;

    UPROPERTY()
    bool bHit;

    FLidarPoint() : Location(FVector::ZeroVector), HitLocation(FVector::ZeroVector),
        Distance(0.0f), bHit(false) {
    }
};

// 扫描参数结构
USTRUCT(BlueprintType)
struct FLidarConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar")
    int32 Channels = 32;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar")
    float HorizontalResolution = 0.2f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar")
    float VerticalFOV = 30.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar")
    float MaxRange = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar")
    float ScanFrequency = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar")
    bool bVisualizePoints = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar")
    FColor PointColor = FColor::Green;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class VEHICLEPROJECT_API ULidarComponent : public USceneComponent
{
    GENERATED_BODY()

public:
    ULidarComponent();

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

public:
    // 配置参数
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lidar")
    FLidarConfig LidarConfig;

    // 开始扫描
    UFUNCTION(BlueprintCallable, Category = "Lidar")
    void StartScanning();

    // 停止扫描
    UFUNCTION(BlueprintCallable, Category = "Lidar")
    void StopScanning();

    // 获取最新点云数据 - 修复：返回最新扫描的点云
    UFUNCTION(BlueprintCallable, Category = "Lidar")
    TArray<FVector> GetLatestPointCloud() const { return LatestPointCloud; }

    // 获取处理后的点云（与可视化一致）
    UFUNCTION(BlueprintCallable, Category = "Lidar")
    TArray<FVector> GetProcessedPointCloud() const { return ProcessedPointCloud; }

    // 获取原始点数据
    UFUNCTION(BlueprintCallable, Category = "Lidar")
    TArray<FLidarPoint> GetRawPointData() const { return PointCloudData; }

    // 保存点云到文件
    UFUNCTION(BlueprintCallable, Category = "Lidar")
    void SavePointCloudToFile(const FString& Filename);

    // 检查是否正在扫描
    UFUNCTION(BlueprintCallable, Category = "Lidar")
    bool IsScanning() const { return bIsScanning; }

    // 获取扫描到的点数
    UFUNCTION(BlueprintCallable, Category = "Lidar")
    int32 GetPointCount() const { return LatestPointCloud.Num(); }

    // 强制立即扫描一次
    UFUNCTION(BlueprintCallable, Category = "Lidar")
    void ForceScan();

private:
    // 执行一次扫描
    void PerformScan();

    // 扫描定时器回调
    void ScanTimerCallback();

    // 计算射线方向
    FVector CalculateRayDirection(float HorizontalAngle, float VerticalAngle) const;

    // 扫描定时器句柄
    FTimerHandle ScanTimerHandle;

    // 点云数据存储
    TArray<FLidarPoint> PointCloudData;

    // 处理后的点云位置（用于可视化）
    TArray<FVector> ProcessedPointCloud;

    // 最新点云数据（供外部读取，不会被清空）
    TArray<FVector> LatestPointCloud;

    // 是否正在扫描
    bool bIsScanning;

    // 当前水平角度
    float CurrentHorizontalAngle;
};