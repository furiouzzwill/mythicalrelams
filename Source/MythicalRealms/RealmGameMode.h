#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SaveGame.h"
#include "InputCoreTypes.h"
#include "Misc/EngineVersionComparison.h"
#include "RealmIdentity.h"
#include "RealmPurse.h"
#include "RealmGameMode.generated.h"

class ARealmWorld;
class ARealmStudio;
class APlayerStart;
class UCameraComponent;
class UProceduralMeshComponent;
class USpringArmComponent;

struct FRealmHero
{
    FString Name;
    int32 Origin = 0;
    int32 Portrait = 0;
    TArray<int32> Choices;

    bool IsValid() const
    {
        return FRealmIdentityRules::IsChoice(Origin, Portrait)
            && FRealmIdentityRules::IsName(*Name, Name.Len());
    }
};

UCLASS()
class MYTHICALREALMS_API ARealmController : public APlayerController
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;
#if UE_VERSION_NEWER_THAN(5, 8, 0)
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
#else
    virtual bool InputKey(const FInputKeyParams& Params) override;
#endif
};

UCLASS()
class MYTHICALREALMS_API ARealmGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ARealmGameMode();

    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

    UPROPERTY(Transient)
    TObjectPtr<ARealmWorld> Island;

private:
    UPROPERTY(Transient)
    TObjectPtr<APlayerStart> Arrival;
};

UCLASS()
class MYTHICALREALMS_API URealmJourney : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(SaveGame)
    int32 Sigils = 0;

    UPROPERTY(SaveGame)
    int32 Gold = 1000;

    UPROPERTY(SaveGame)
    int32 RewardedSeals = 0;

    UPROPERTY(SaveGame)
    FString HomeId;

    UPROPERTY(SaveGame)
    FString HeroName;

    UPROPERTY(SaveGame)
    int32 HeroOrigin = -1;

    UPROPERTY(SaveGame)
    int32 HeroPortrait = -1;

    UPROPERTY(SaveGame)
    TArray<int32> HeroChoices;
};

UCLASS()
class MYTHICALREALMS_API ARealmExplorer : public ACharacter
{
    GENERATED_BODY()

public:
    ARealmExplorer();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

    ARealmWorld* Map() const;
    void CreatorInput(const FKey& Key);

    FRealmHero Hero;
    FRealmHero Draft;
    bool bShowCreator = false;
    bool bRename = false;
    bool bCloseUp = true;
    float PreviewYaw = 0;
    int32 ChoiceRow = 0;

    UPROPERTY(Transient)
    TObjectPtr<ARealmStudio> Studio;

    FString NameError;
    int32 NextObjective() const;
    int32 NearbyShrine() const;
    bool HasSeal(int32 Index) const { return (Sigils & (1 << Index)) != 0; }
    int32 SealCount() const { return HasSeal(0) + HasSeal(1) + HasSeal(2) + HasSeal(3); }
    bool bShowAtlas = false;
    int32 TownSheet = INDEX_NONE;
    FString Notice;
    FRealmPurse Purse;
    int32 HomeIndex = INDEX_NONE;
    int32 PendingHouse = INDEX_NONE;
    bool bSelling = false;
    bool bShowVillageBook = false;
    int32 VillageIndex = 0;
    int32 ListingIndex = 0;
    float RestedSeconds = 0;
    int32 NearbyHome() const;
    int32 PropertyValue() const;

private:
    void OpenCreator();
    void NameInput(const FKey& Key);
    void DrawLook(bool bSnap);
    void ChangeChoice(int32 Step);
    void UsePreset();
    void GenerateName();
    void AcceptCharacter();
    void CreateBody();
    void EquipHero();
    void AnimateBody(float DeltaSeconds);
    void StartJourney();
    bool HasPanel() const { return bShowCreator || bShowAtlas || bShowVillageBook || PendingHouse != INDEX_NONE; }
    void ClosePanels();
    bool Relocate(const FVector& Destination, const FRotator& Facing);
    void ShowVillageBook();
    void ChangeVillage(int32 Step);
    void ChangeListing(int32 Step);
    void NextVillage() { ChangeVillage(1); }
    void PreviousVillage() { ChangeVillage(-1); }
    void NextListing() { ChangeListing(1); }
    void PreviousListing() { ChangeListing(-1); }
    void VisitListing();
    void InteractWithHouse(int32 Index);
    void OfferSale();
    void ConfirmDeed();
    void CancelDeed();
    void ReturnHome();
    void RestoreHousehold(const URealmJourney& Save);
    void RefreshSpeed();
    void Leap();
    void Stride(float Value);
    void Sidestep(float Value);
    void Pan(float Value);
    void Tilt(float Value);
    void Zoom(float Value);
    void Run();
    void Walk();
    void ToggleAtlas();
    void NextTownPlan();
    void Attune();
    void Travel(int32 Index);
    void VisitHighcourt() { Travel(0); }
    void VisitElderbough() { Travel(1); }
    void VisitFrosthold() { Travel(2); }
    void VisitBlackspire() { Travel(3); }
    void VisitMeridian() { Travel(4); }
    void ReturnToTown();
    void RestartQuest();
    void SaveProgress();
    void Announce(const FString& Text);

    int32 Sigils = 0;
    float NoticeTimer = 0;
    bool bSprinting = false;
    bool bResumeJourney = false;
    FString PriorName;
    bool bReplaceName = true;
    bool bGeneratedName = false;

    UPROPERTY(VisibleAnywhere, Category="Mythical Realms")
    TObjectPtr<USpringArmComponent> CameraArm;

    UPROPERTY(VisibleAnywhere, Category="Mythical Realms")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(VisibleAnywhere, Category="Mythical Realms")
    TArray<TObjectPtr<UProceduralMeshComponent>> Body;

    FVector BodyScale = FVector::OneVector;
    TArray<FVector> CoatRest;
    TArray<FVector> CoatPose;
    bool bCoatMoving = false;
    float CameraDistance = 380.0f;
    float StepPhase = 0;
    float MoveAmount = 0;
    float SprintAmount = 0;
    float AirAmount = 0;
    bool bBodyReady = false;
    bool bBodyHidden = false;
};
