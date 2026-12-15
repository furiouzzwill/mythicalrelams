#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RealmIdentity.h"
#include "RealmStudio.generated.h"

class UProceduralMeshComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

struct FRealmStyleChoice
{
    FString Label;
    TArray<FString> Names;
    TArray<FLinearColor> Colors;
};

struct FRealmPart
{
    struct FSpan
    {
        int32 Joint, First, End;
    };

    int32 Offset = 0;
    int32 Vertices = 0;
    int32 Indices = 0;
    int32 Tint = INDEX_NONE;
    TArray<int32> When;
    TArray<FSpan> Rig;
};

/** An isolated, lit portrait stage. It only captures while the view changes. */
UCLASS(Transient, NotPlaceable)
class MYTHICALREALMS_API ARealmStudio : public AActor
{
    GENERATED_BODY()

public:
    ARealmStudio();
    virtual void Tick(float DeltaSeconds) override;
    bool InitializeStudio();
    void Resolve(int32 Origin, int32 Preset, TArray<int32>& Choices) const;
    void ApplyLook(int32 Origin, const TArray<int32>& Choices);
    bool Dress(const TArray<TObjectPtr<UProceduralMeshComponent>>& Body, FVector& OutScale) const;
    void SetView(bool bCloseUp, float Yaw, bool bSnap = false);

    TArray<FRealmStyleChoice> Features;
    bool bReady = false;

    UPROPERTY(Transient)
    TObjectPtr<UTextureRenderTarget2D> Picture;

private:
    bool LoadWardrobe();
    bool IsOutfit(const TArray<int32>& Choices) const;
    void BuildSet();
    void MoveCamera();

    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Avatar;

    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Surround;

    UPROPERTY()
    TObjectPtr<USceneCaptureComponent2D> Lens;

    TArray<TArray<int32>> Presets;
    TArray<FRealmPart> Parts;
    TArray<FVector> Scales;
    TArray<uint8> Packed;
    TArray<int32> CurrentChoices;
    int32 CurrentOrigin = INDEX_NONE;
    int32 CaptureFrames = 0;
    float CurrentYaw = 0;
    float TargetYaw = 0;
    float HeadWeight = 0;
    float TargetHeadWeight = 0;
};
