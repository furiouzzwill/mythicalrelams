#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RealmWorld.generated.h"

class FJsonObject;
class UMaterialInterface;

struct FRealmPlace
{
    FString Town;
    FString Realm;
    FVector Center = FVector::ZeroVector;
};

struct FRealmVillage
{
    FString Name;
    int32 Realm = 0;
    FString Feature;
    FVector Center = FVector::ZeroVector;
    TArray<int32> Homes;
};

struct FRealmHome
{
    FString Id;
    FString Name;
    int32 Village = INDEX_NONE;
    int32 Price = 0;
    int32 Tier = 0;
    int32 Variant = 0;
    FRotator Facing = FRotator::ZeroRotator;
    FVector Approach = FVector::ZeroVector;
    FVector Center = FVector::ZeroVector;
    FVector Door = FVector::ZeroVector;
};

struct FRealmLandmark
{
    FString Name;
    FVector2D Position;
};

struct FRealmFootprint
{
    FVector2D Position;
    FVector2D HalfWidth;
    FVector2D HalfDepth;
};

UCLASS()
class MYTHICALREALMS_API ARealmWorld : public AActor
{
    GENERATED_BODY()

public:
    ARealmWorld();

    /** Generate a transient mesh preview at the level origin. Play builds automatically. */
    UFUNCTION(CallInEditor, Category="Mythical Realms")
    void BuildPreview();

    UFUNCTION(CallInEditor, Category="Mythical Realms")
    void ClearPreview();

    static FVector ToUnreal(double East, double South, double Height)
    {
        return FVector(-South * 100.0, East * 100.0, Height * 100.0);
    }

    FVector Arrival(int32 Index) const;
    int32 NearestPlace(const FVector& Location) const;

    TArray<FRealmPlace> Places;
    TArray<FRealmVillage> Villages;
    TArray<FRealmHome> Homes;
    TArray<TArray<FVector2D>> Roads;
    TArray<FRealmLandmark> Landmarks;
    TArray<FRealmFootprint> Footprints;
    FString LoadError;
    bool bMissingMaterial = false;

private:
    bool ReadAtlas(const FString& Path);
    bool ReadVillages(const TSharedPtr<FJsonObject>& Data);
    bool ReadGeometry(const FString& Path, UMaterialInterface* Material);
    void CreateDaylight();

    UPROPERTY(Transient)
    TArray<TObjectPtr<USceneComponent>> Generated;
};
