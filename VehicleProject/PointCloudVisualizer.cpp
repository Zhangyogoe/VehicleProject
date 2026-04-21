#include "PointCloudVisualizer.h"
#include "UObject/ConstructorHelpers.h"

APointCloudVisualizer::APointCloudVisualizer()
{
    PrimaryActorTick.bCanEverTick = false;
    PointSize = 5.0f;
    PointColor = FColor::Green;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    InstancedMeshComponent = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("InstancedMesh"));
    InstancedMeshComponent->SetupAttachment(RootComponent);
    InstancedMeshComponent->SetCastShadow(false);
    InstancedMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        InstancedMeshComponent->SetStaticMesh(CubeMesh.Object);
    }

    static ConstructorHelpers::FObjectFinder<UMaterial> Mat(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
    if (Mat.Succeeded())
    {
        InstancedMeshComponent->SetMaterial(0, Mat.Object);
    }
}

void APointCloudVisualizer::BeginPlay()
{
    Super::BeginPlay();
    if (InstancedMeshComponent->GetStaticMesh())
    {
        UMaterialInterface* CurrentMat = InstancedMeshComponent->GetMaterial(0);
        if (CurrentMat)
        {
            DynamicMaterial = UMaterialInstanceDynamic::Create(CurrentMat, this);
            InstancedMeshComponent->SetMaterial(0, DynamicMaterial);
            SetPointColor(PointColor);
        }
    }
}

void APointCloudVisualizer::SetPointData(const TArray<FVector>& Points)
{
    CurrentPoints = Points;
}

void APointCloudVisualizer::ClearPoints()
{
    CurrentPoints.Empty();
    if (InstancedMeshComponent) InstancedMeshComponent->ClearInstances();
}

void APointCloudVisualizer::UpdateInstancedMesh()
{
    if (!InstancedMeshComponent) return;
    InstancedMeshComponent->ClearInstances();

    if (CurrentPoints.Num() == 0) return;

    TArray<FTransform> Transforms;
    Transforms.Reserve(CurrentPoints.Num());

    FVector Scale(PointSize / 100.0f); // 假设Cube是100cm，缩放到 PointSize

    for (const FVector& P : CurrentPoints)
    {
        Transforms.Emplace(FQuat::Identity, P, Scale);
    }

    InstancedMeshComponent->AddInstances(Transforms, false);
}

void APointCloudVisualizer::SetPointColor(FColor NewColor)
{
    PointColor = NewColor;
    if (DynamicMaterial)
    {
        DynamicMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(PointColor));
    }
}

void APointCloudVisualizer::SetPointSize(float NewSize)
{
    PointSize = NewSize;
}