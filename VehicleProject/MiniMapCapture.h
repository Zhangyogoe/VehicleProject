#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "MiniMapCapture.generated.h"

UCLASS()
class VEHICLEPROJECT_API AMiniMapCapture : public AActor
{
    GENERATED_BODY()

public:
    AMiniMapCapture();

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

public:
    UFUNCTION(BlueprintCallable, Category = "MiniMap")
    void InitializeCapture(const FVector& InCenter, float InWorldSize);

    UFUNCTION(BlueprintCallable, Category = "MiniMap")
    UTextureRenderTarget2D* GetRenderTarget() const { return RenderTarget; }

    UFUNCTION(BlueprintCallable, Category = "MiniMap")
    float GetWorldSize() const { return WorldSize; }

    UFUNCTION(BlueprintCallable, Category = "MiniMap")
    FVector GetWorldCenter() const { return WorldCenter; }

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Capture", meta = (AllowPrivateAccess = "true"))
    USceneCaptureComponent2D* SceneCapture;

    UPROPERTY()
    UTextureRenderTarget2D* RenderTarget;

    float WorldSize;
    FVector WorldCenter;
};