#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "RealmHUD.generated.h"

class ARealmExplorer;
class ARealmWorld;
class UTexture2D;

UCLASS()
class MYTHICALREALMS_API ARealmHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

private:
    void DrawCreator(const ARealmExplorer& Explorer, const ARealmWorld& Island);
    void DrawModel(const ARealmExplorer& Explorer, float X, float Y, float W, float H);
    void DrawVillageBook(const ARealmExplorer& Explorer, const ARealmWorld& Island);
    void DrawTransfer(const ARealmExplorer& Explorer, const ARealmWorld& Island);
    void DrawTownPlan(const ARealmExplorer& Explorer, const ARealmWorld& Island);
    void DrawAtlas(const ARealmExplorer& Explorer, const ARealmWorld& Island, float Yaw);
    void DrawBearing(const ARealmExplorer& Explorer, const ARealmWorld& Island, float Yaw);
    void Label(const FString& Text, float X, float Y, float Size, FLinearColor Color, float MaxWidth = 0);
    void Diamond(float X, float Y, float Radius, FLinearColor Color, float Weight);
    void Frame(float X, float Y, float W, float H, FLinearColor Color);

    float Wpx = 0, Hpx = 0, Unit = 1;
    bool bTriedSurvey = false;
    bool bTriedBackdrop = false;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> CreatorBackdrop;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> Survey;

    UPROPERTY(Transient)
    TMap<int32, TObjectPtr<UTexture2D>> HomePortraits;
};
