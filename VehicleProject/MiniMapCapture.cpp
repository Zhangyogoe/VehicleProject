#include "MiniMapCapture.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"

AMiniMapCapture::AMiniMapCapture()
{
    PrimaryActorTick.bCanEverTick = true;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCapture"));
    SceneCapture->SetupAttachment(RootComponent);
    SceneCapture->ProjectionType = ECameraProjectionMode::Orthographic;
    SceneCapture->bCaptureEveryFrame = true;
    SceneCapture->bCaptureOnMovement = true;
    SceneCapture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
    SceneCapture->CaptureSource = SCS_SceneColorHDR;

    RenderTarget = nullptr;

    WorldSize = 1000.0f;
    WorldCenter = FVector::ZeroVector;
}

void AMiniMapCapture::BeginPlay()
{
    AActor::BeginPlay();
}

void AMiniMapCapture::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void AMiniMapCapture::InitializeCapture(const FVector& InCenter, float InWorldSize)
{
    if (WorldCenter.Equals(InCenter, 1.0f) && FMath::IsNearlyEqual(WorldSize, InWorldSize, 1.0f))
    {
        UE_LOG(LogTemp, Log, TEXT("MiniMapCapture already initialized with same parameters, skipping."));
        return;
    }

    WorldCenter = InCenter;
    WorldSize = InWorldSize;

    if (!RenderTarget)
    {
        RenderTarget = NewObject<UTextureRenderTarget2D>(this);
        if (RenderTarget)
        {
            RenderTarget->InitAutoFormat(512, 512);
            RenderTarget->RenderTargetFormat = RTF_RGBA8;
            RenderTarget->ClearColor = FLinearColor::Black;
            RenderTarget->UpdateResource();
            UE_LOG(LogTemp, Log, TEXT("RenderTarget created: %p, Resource=%p"), RenderTarget, RenderTarget->GetResource());
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("Failed to create RenderTarget!"));
        }
    }

    if (SceneCapture)
    {
        SceneCapture->TextureTarget = RenderTarget;
        SceneCapture->OrthoWidth = WorldSize * 100.0f;

        // 确保渲染所有标准几何体
        SceneCapture->ShowFlags.SetStaticMeshes(true);
        SceneCapture->ShowFlags.SetLandscape(true);
        SceneCapture->ShowFlags.SetInstancedStaticMeshes(true);
        SceneCapture->ShowFlags.SetTranslucency(true);
        SceneCapture->ShowFlags.SetPostProcessing(false);
        SceneCapture->ShowFlags.SetAntiAliasing(false);
        SceneCapture->ShowFlags.SetMotionBlur(false);
        SceneCapture->ShowFlags.SetDepthOfField(false);
        SceneCapture->ShowFlags.SetBloom(false);
        SceneCapture->ShowFlags.SetEyeAdaptation(false);

        // 相机高度
        float CameraHeight = 5000.0f; // 可自行调整
        SetActorLocation(WorldCenter + FVector(0, 0, CameraHeight));

        // 【修改点】相机旋转：俯视并向右旋转90度，使地图顺时针旋转90度
        SetActorRotation(FRotator(-90.0f, -90.0f, 0.0f));

        UE_LOG(LogTemp, Log, TEXT("MiniMapCapture Initialized: Center=(%.2f, %.2f, %.2f), Size=%.2fm, OrthoWidth=%.2fcm, CameraHeight=%.2f"),
            WorldCenter.X, WorldCenter.Y, WorldCenter.Z, WorldSize, SceneCapture->OrthoWidth, CameraHeight);

        // 强制捕获一帧
        SceneCapture->CaptureScene();
    }
}