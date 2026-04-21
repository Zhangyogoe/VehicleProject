#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "PointCloudVisualizer.generated.h"

UCLASS()
class VEHICLEPROJECT_API APointCloudVisualizer : public AActor
{
    GENERATED_BODY()

public:
    APointCloudVisualizer();

    // === Manager 需要调用的公共接口 ===

    // 设置数据
    UFUNCTION(BlueprintCallable)
    void SetPointData(const TArray<FVector>& Points);

    // 清空数据
    UFUNCTION(BlueprintCallable)
    void ClearPoints();

    // 更新渲染
    UFUNCTION(BlueprintCallable)
    void UpdateInstancedMesh();

    // 设置样式
    UFUNCTION(BlueprintCallable)
    void SetPointColor(FColor NewColor);

    UFUNCTION(BlueprintCallable)
    void SetPointSize(float NewSize);

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    UInstancedStaticMeshComponent* InstancedMeshComponent;

    TArray<FVector> CurrentPoints;

    UPROPERTY()
    UMaterialInstanceDynamic* DynamicMaterial;

    UPROPERTY(EditAnywhere, Category = "Config")
    float PointSize;

    UPROPERTY(EditAnywhere, Category = "Config")
    FColor PointColor;
};