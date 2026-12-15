#include "RealmGameMode.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#if UE_VERSION_NEWER_THAN(5, 8, 0)
#include "InputKeyEventArgs.h"
#endif
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "RealmHUD.h"
#include "RealmStudio.h"
#include "RealmWorld.h"

namespace
{
    const FString RealmSlot(TEXT("MythicalRealms_Journey_v1"));
}

ARealmGameMode::ARealmGameMode()
{
    PlayerControllerClass = ARealmController::StaticClass();
    DefaultPawnClass = ARealmExplorer::StaticClass();
    HUDClass = ARealmHUD::StaticClass();
}

void ARealmGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
    for (TActorIterator<ARealmWorld> It(GetWorld()); It; ++It)
    {
        Island = *It;
        break;
    }
    if (!Island)
    {
        Island = GetWorld()->SpawnActor<ARealmWorld>();
    }
    if (!Island)
    {
        ErrorMessage = TEXT("Could not initialize the realm.");
        return;
    }
    Island->BuildPreview();

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Arrival = GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(),
        Island->Arrival(0), FRotator::ZeroRotator, Params);
}

AActor* ARealmGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    return Arrival ? Arrival.Get() : Super::ChoosePlayerStart_Implementation(Player);
}

void ARealmController::BeginPlay()
{
    Super::BeginPlay();
    if (PlayerCameraManager)
    {
        PlayerCameraManager->ViewPitchMin = -65.0f;
        PlayerCameraManager->ViewPitchMax = 32.0f;
    }
}

ARealmExplorer::ARealmExplorer()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(37, 92);
    CreateBody();

    CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    CameraArm->SetupAttachment(GetCapsuleComponent());
    CameraArm->SetRelativeLocation(FVector(0, 0, 30));
    CameraArm->TargetArmLength = CameraDistance;
    CameraArm->SocketOffset = FVector(0, 36, 0);
    CameraArm->bUsePawnControlRotation = true;
    CameraArm->bDoCollisionTest = true;
    CameraArm->ProbeChannel = ECC_Camera;
    CameraArm->ProbeSize = 14.0f;
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
    FollowCamera->SetFieldOfView(80.0f);

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0, 720, 0);
    GetCharacterMovement()->MaxWalkSpeed = 620;
    GetCharacterMovement()->MaxAcceleration = 3700;
    GetCharacterMovement()->JumpZVelocity = 535;
    GetCharacterMovement()->AirControl = 0.45f;
    GetCharacterMovement()->SetWalkableFloorAngle(49);
}

ARealmWorld* ARealmExplorer::Map() const
{
    const ARealmGameMode* Mode = GetWorld()->GetAuthGameMode<ARealmGameMode>();
    return Mode ? Mode->Island.Get() : nullptr;
}

void ARealmExplorer::BeginPlay()
{
    Super::BeginPlay();
    if (!Map() || Map()->Places.IsEmpty())
    {
        GetCharacterMovement()->DisableMovement();
        return;
    }
    FActorSpawnParameters StageParams;
    StageParams.Owner = this;
    StageParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Studio = GetWorld()->SpawnActor<ARealmStudio>(ARealmStudio::StaticClass(),
        FVector(620000, 620000, 28000), FRotator::ZeroRotator, StageParams);
    if (Studio)
    {
        Studio->InitializeStudio();
    }

    if (UGameplayStatics::DoesSaveGameExist(RealmSlot, 0))
    {
        if (const auto* Save = Cast<URealmJourney>(UGameplayStatics::LoadGameFromSlot(RealmSlot, 0)))
        {
            FRealmHero SavedHero;
            SavedHero.Name = Save->HeroName;
            SavedHero.Origin = Save->HeroOrigin;
            SavedHero.Portrait = Save->HeroPortrait;
            if (SavedHero.IsValid())
            {
                SavedHero.Choices = Save->HeroChoices;
                if (Studio)
                {
                    Studio->Resolve(SavedHero.Origin, SavedHero.Portrait, SavedHero.Choices);
                }
                Hero = MoveTemp(SavedHero);
            }
            Sigils = Save->Sigils & 31;
            RestoreHousehold(*Save);
            if (Hero.IsValid() && Save->HeroChoices != Hero.Choices)
            {
                // Migrate a portrait-only save after restoring inventory and quest state.
                SaveProgress();
            }
        }
    }
    if (Hero.IsValid())
    {
        EquipHero();
        bResumeJourney = true;
    }
    else
    {
        OpenCreator();
    }
}

void ARealmExplorer::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (EndPlayReason == EEndPlayReason::Destroyed && IsValid(Studio.Get()))
    {
        Studio->Destroy();
    }
    Super::EndPlay(EndPlayReason);
}

void ARealmExplorer::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("Stride", this, &ARealmExplorer::Stride);
    Input->BindAxis("Sidestep", this, &ARealmExplorer::Sidestep);
    Input->BindAxis("LookHorizontal", this, &ARealmExplorer::Pan);
    Input->BindAxis("LookVertical", this, &ARealmExplorer::Tilt);
    Input->BindAxis("Zoom", this, &ARealmExplorer::Zoom);
    Input->BindAction("EditCharacter", IE_Pressed, this, &ARealmExplorer::OpenCreator);
    Input->BindAction("Leap", IE_Pressed, this, &ARealmExplorer::Leap);
    Input->BindAction("Leap", IE_Released, this, &ACharacter::StopJumping);
    Input->BindAction("Sprint", IE_Pressed, this, &ARealmExplorer::Run);
    Input->BindAction("Sprint", IE_Released, this, &ARealmExplorer::Walk);
    Input->BindAction("Attune", IE_Pressed, this, &ARealmExplorer::Attune);
    Input->BindAction("Atlas", IE_Pressed, this, &ARealmExplorer::ToggleAtlas);
    Input->BindAction("TownPlan", IE_Pressed, this, &ARealmExplorer::NextTownPlan);
    Input->BindAction("VillageBook", IE_Pressed, this, &ARealmExplorer::ShowVillageBook);
    Input->BindAction("PreviousVillage", IE_Pressed, this, &ARealmExplorer::PreviousVillage);
    Input->BindAction("NextVillage", IE_Pressed, this, &ARealmExplorer::NextVillage);
    Input->BindAction("PreviousListing", IE_Pressed, this, &ARealmExplorer::PreviousListing);
    Input->BindAction("NextListing", IE_Pressed, this, &ARealmExplorer::NextListing);
    Input->BindAction("VisitListing", IE_Pressed, this, &ARealmExplorer::VisitListing);
    Input->BindAction("ConfirmDeed", IE_Pressed, this, &ARealmExplorer::ConfirmDeed);
    Input->BindAction("CancelDeed", IE_Pressed, this, &ARealmExplorer::CancelDeed);
    Input->BindAction("SellHome", IE_Pressed, this, &ARealmExplorer::OfferSale);
    Input->BindAction("ReturnHome", IE_Pressed, this, &ARealmExplorer::ReturnHome);
    Input->BindAction("Return", IE_Pressed, this, &ARealmExplorer::ReturnToTown);
    Input->BindAction("RestartQuest", IE_Pressed, this, &ARealmExplorer::RestartQuest);
    Input->BindAction("Travel1", IE_Pressed, this, &ARealmExplorer::VisitHighcourt);
    Input->BindAction("Travel2", IE_Pressed, this, &ARealmExplorer::VisitElderbough);
    Input->BindAction("Travel3", IE_Pressed, this, &ARealmExplorer::VisitFrosthold);
    Input->BindAction("Travel4", IE_Pressed, this, &ARealmExplorer::VisitBlackspire);
    Input->BindAction("Travel5", IE_Pressed, this, &ARealmExplorer::VisitMeridian);
}

void ARealmExplorer::Stride(float Value)
{
    if (!HasPanel())
    {
        const FRotator Heading(0, GetControlRotation().Yaw, 0);
        AddMovementInput(Heading.Vector(), Value);
    }
}

void ARealmExplorer::Sidestep(float Value)
{
    if (!HasPanel())
    {
        const FRotator Heading(0, GetControlRotation().Yaw, 0);
        AddMovementInput(Heading.RotateVector(FVector::RightVector), Value);
    }
}

void ARealmExplorer::Pan(float Value) { if (!HasPanel()) AddControllerYawInput(Value); }
void ARealmExplorer::Tilt(float Value) { if (!HasPanel()) AddControllerPitchInput(Value); }
void ARealmExplorer::Zoom(float Value)
{
    if (!HasPanel() && Value != 0)
    {
        CameraDistance = FMath::Clamp(CameraDistance - Value * 40.0f, 195.0f, 650.0f);
    }
}

void ARealmExplorer::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime, OutResult);
    // The spring arm can retract all the way into the hero in a tight corner.
    // Use the actual camera position so the body returns as soon as it clears.
    const double Distance = FVector::Dist(OutResult.Location, CameraArm->GetComponentLocation());
    const bool bHide = Distance < (bBodyHidden ? 72.0 : 62.0);
    if (bHide != bBodyHidden)
    {
        bBodyHidden = bHide;
        for (UProceduralMeshComponent* Piece : Body)
        {
            Piece->SetHiddenInGame(bHide);
        }
    }
}

void ARealmExplorer::Leap() { if (!HasPanel()) Jump(); }
void ARealmExplorer::Run() { if (!bShowCreator) { bSprinting = true; RefreshSpeed(); } }
void ARealmExplorer::Walk() { bSprinting = false; RefreshSpeed(); }

void ARealmExplorer::RefreshSpeed()
{
    const float Sprint = RestedSeconds > 0 ? 1562.5f : 1250.0f;
    GetCharacterMovement()->MaxWalkSpeed = bSprinting ? Sprint : 620.0f;
}

void ARealmExplorer::ClosePanels()
{
    bShowVillageBook = false;
    bShowAtlas = false;
    TownSheet = INDEX_NONE;
    PendingHouse = INDEX_NONE;
    bSelling = false;
}

void ARealmExplorer::ToggleAtlas()
{
    if (bShowCreator)
    {
        return;
    }
    const bool bOpen = !bShowAtlas;
    ClosePanels();
    bShowAtlas = bOpen;
}

void ARealmExplorer::NextTownPlan()
{
    if (bShowCreator)
    {
        return;
    }
    if (!Map() || Map()->Places.IsEmpty())
    {
        return;
    }
    if (!bShowAtlas)
    {
        ClosePanels();
    }
    bShowAtlas = true;
    if (TownSheet == INDEX_NONE)
    {
        TownSheet = Map()->NearestPlace(GetActorLocation()) % 4;
    }
    else
    {
        TownSheet = (TownSheet + 1) % 4;
    }
}

void ARealmExplorer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bShowCreator)
    {
        return;
    }
    if (bResumeJourney && Controller)
    {
        bResumeJourney = false;
        StartJourney();
    }
    CameraArm->TargetArmLength = FMath::FInterpTo(CameraArm->TargetArmLength, CameraDistance, DeltaSeconds, 12.0f);
    AnimateBody(DeltaSeconds);
    if (RestedSeconds > 0)
    {
        RestedSeconds = FMath::Max(0.0f, RestedSeconds - DeltaSeconds);
        if (RestedSeconds == 0)
        {
            RefreshSpeed();
        }
    }
    NoticeTimer -= DeltaSeconds;
    if (NoticeTimer <= 0)
    {
        Notice.Reset();
    }
    const FVector P = GetActorLocation();
    if (P.Z < -100 || FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) > 102200)
    {
        ReturnToTown();
    }
}

void ARealmExplorer::Announce(const FString& Text)
{
    Notice = Text;
    NoticeTimer = 3.2f;
}

void ARealmExplorer::Travel(int32 Index)
{
    if (bShowCreator)
    {
        return;
    }
    ARealmWorld* WorldMap = Map();
    if (!WorldMap || !WorldMap->Places.IsValidIndex(Index))
    {
        return;
    }
    if (Relocate(WorldMap->Arrival(Index), FRotator::ZeroRotator))
    {
        FString ArrivalText = WorldMap->Places[Index].Town + TEXT("   /   ") + WorldMap->Places[Index].Realm;
        if (Index == 3)
        {
            ArrivalText += TEXT("   /   Enemy territory");
        }
        Announce(ArrivalText);
    }
}

bool ARealmExplorer::Relocate(const FVector& Destination, const FRotator& Facing)
{
    ClosePanels();
    if (!TeleportTo(Destination, Facing))
    {
        Announce(TEXT("The landing is blocked."));
        return false;
    }
    if (Controller)
    {
        Controller->SetControlRotation(FRotator(-12, Facing.Yaw, 0));
    }
    GetCharacterMovement()->StopMovementImmediately();
    StepPhase = MoveAmount = SprintAmount = AirAmount = 0;
    return true;
}

void ARealmExplorer::ReturnToTown()
{
    if (bShowCreator)
    {
        return;
    }
    if (HomeIndex != INDEX_NONE)
    {
        ReturnHome();
    }
    else if (const auto* WorldMap = Map())
    {
        Travel(WorldMap->NearestPlace(GetActorLocation()));
    }
}

int32 ARealmExplorer::NearbyShrine() const
{
    const auto* WorldMap = Map();
    if (!WorldMap)
    {
        return INDEX_NONE;
    }
    const int32 I = WorldMap->NearestPlace(GetActorLocation());
    if (I != INDEX_NONE)
    {
        const FVector Delta = GetActorLocation() - WorldMap->Places[I].Center;
        if (Delta.Size2D() <= 600 && FMath::Abs(Delta.Z) < 600)
        {
            return I;
        }
    }
    return INDEX_NONE;
}

int32 ARealmExplorer::NextObjective() const
{
    if (SealCount() == 4)
    {
        return HasSeal(4) ? INDEX_NONE : 4;
    }
    const auto* WorldMap = Map();
    if (!WorldMap || WorldMap->Places.Num() != 5)
    {
        return INDEX_NONE;
    }
    int32 Best = INDEX_NONE;
    double MinDist = TNumericLimits<double>::Max();
    for (int32 I = 0; I < 4; ++I)
    {
        const double Dist = FVector::DistSquared2D(GetActorLocation(), WorldMap->Places[I].Center);
        if (!HasSeal(I) && Dist < MinDist)
        {
            MinDist = Dist;
            Best = I;
        }
    }
    return Best;
}

void ARealmExplorer::Attune()
{
    if (HasPanel())
    {
        return;
    }
    const int32 House = NearbyHome();
    if (House != INDEX_NONE)
    {
        InteractWithHouse(House);
        return;
    }
    const int32 I = NearbyShrine();
    if (I == INDEX_NONE)
    {
        Announce(TEXT("Approach within 6 m of a shrine."));
    }
    else if (HasSeal(I))
    {
        Announce(TEXT("This shrine is already attuned."));
    }
    else if (I == 4 && SealCount() < 4)
    {
        Announce(TEXT("Gather the four realm seals first."));
    }
    else
    {
        Sigils |= (1 << I);
        const int32 Earned = Purse.Award(Sigils);
        FString Message = I == 4 ? FString(TEXT("The pact is restored. All four realms stand together."))
            : Map()->Places[I].Realm + TEXT(" seal claimed");
        if (Earned > 0)
        {
            Message += FString::Printf(TEXT("    +%d gold"), Earned);
        }
        Announce(Message);
        SaveProgress();
    }
}

void ARealmExplorer::RestartQuest()
{
    if (bShowAtlas && HasSeal(4))
    {
        Sigils = 0;
        StartJourney();
        Announce(TEXT("A new journey begins."));
        SaveProgress();
    }
}

void ARealmExplorer::SaveProgress()
{
    URealmJourney* Save = NewObject<URealmJourney>();
    Save->HeroName = Hero.Name;
    Save->HeroOrigin = Hero.Origin;
    Save->HeroPortrait = Hero.Portrait;
    Save->HeroChoices = Hero.Choices;
    Save->Sigils = Sigils;
    Save->Gold = Purse.Gold;
    Save->RewardedSeals = Purse.RewardedSeals;
    if (Map() && Map()->Homes.IsValidIndex(HomeIndex))
    {
        Save->HomeId = Map()->Homes[HomeIndex].Id;
    }
    if (!UGameplayStatics::SaveGameToSlot(Save, RealmSlot, 0))
    {
        Announce(TEXT("Unable to save. Progress remains for this session."));
    }
}

void ARealmExplorer::RestoreHousehold(const URealmJourney& Save)
{
    // Saved deeds use permanent IDs. Recover the balance if a newer export
    // removed the house, or if this save predates housing and its seal payouts.
    HomeIndex = Map()->Homes.IndexOfByPredicate([&Save](const FRealmHome& House)
    {
        return House.Id == Save.HomeId;
    });
    FRealmPurse Expected;
    Expected.Award(Save.RewardedSeals & 15);
    if (PropertyValue() > Expected.Gold)
    {
        HomeIndex = INDEX_NONE;
    }
    Purse.RewardedSeals = Expected.RewardedSeals;
    Purse.Gold = Save.Gold;
    if (Purse.Gold != Expected.Gold - PropertyValue())
    {
        Purse.Gold = Expected.Gold - PropertyValue();
    }
    const int32 BackPay = Purse.Award(Sigils);
    // Defer rewriting a pre-creator save until character creation succeeds.
    if (Hero.IsValid() && (BackPay || Save.Gold != Purse.Gold
        || (!Save.HomeId.IsEmpty() && HomeIndex == INDEX_NONE)))
    {
        SaveProgress();
    }
}

int32 ARealmExplorer::PropertyValue() const
{
    const auto* Island = Map();
    return Island && Island->Homes.IsValidIndex(HomeIndex) ? Island->Homes[HomeIndex].Price : 0;
}

int32 ARealmExplorer::NearbyHome() const
{
    const auto* Island = Map();
    if (!Island)
    {
        return INDEX_NONE;
    }
    const FVector Here = GetActorLocation();
    for (int32 I = 0; I < Island->Homes.Num(); ++I)
    {
        const auto& House = Island->Homes[I];
        if (FMath::Abs(Here.Z - House.Center.Z) < 300
            && ((Here - House.Door).Size2D() <= 400 || (Here - House.Center).Size2D() <= 550))
        {
            return I;
        }
    }
    return INDEX_NONE;
}

void ARealmExplorer::ShowVillageBook()
{
    if (bShowCreator)
    {
        return;
    }
    const bool bClose = bShowVillageBook;
    ClosePanels();
    const auto* Island = Map();
    if (bClose || !Island || Island->Villages.IsEmpty())
    {
        return;
    }
    bShowVillageBook = true;
    double Distance = TNumericLimits<double>::Max();
    ListingIndex = 0;
    for (int32 I = 0; I < Island->Villages.Num(); ++I)
    {
        const auto& Village = Island->Villages[I];
        for (int32 J = 0; J < Village.Homes.Num(); ++J)
        {
            const auto& House = Island->Homes[Village.Homes[J]];
            const double Range = FVector::DistSquared2D(GetActorLocation(), House.Door);
            if (Range < Distance)
            {
                Distance = Range;
                VillageIndex = I;
                ListingIndex = J;
            }
        }
    }
}

void ARealmExplorer::ChangeVillage(int32 Step)
{
    if (bShowVillageBook)
    {
        const int32 Count = Map()->Villages.Num();
        VillageIndex = (VillageIndex + Count + Step) % Count;
        ListingIndex = 0;
    }
}

void ARealmExplorer::ChangeListing(int32 Step)
{
    if (bShowVillageBook)
    {
        const int32 Count = Map()->Villages[VillageIndex].Homes.Num();
        ListingIndex = (ListingIndex + Count + Step) % Count;
    }
}

void ARealmExplorer::VisitListing()
{
    if (bShowVillageBook)
    {
        const auto& Village = Map()->Villages[VillageIndex];
        const auto& House = Map()->Homes[Village.Homes[ListingIndex]];
        if (Relocate(House.Approach + FVector(0, 0, 114), House.Facing))
        {
            Announce(House.Name + TEXT("   /   ") + Village.Name + TEXT("   /   Walk to the door"));
        }
    }
}

void ARealmExplorer::ReturnHome()
{
    if (bShowCreator)
    {
        return;
    }
    const auto* Island = Map();
    if (!Island || !Island->Homes.IsValidIndex(HomeIndex))
    {
        ClosePanels();
        Announce(TEXT("You have no home yet. Press V to browse the villages."));
        return;
    }
    const auto& House = Island->Homes[HomeIndex];
    const FRotator Exit(0, House.Facing.Yaw + 180.0, 0);
    if (Relocate(House.Center + FVector(0, 0, 114), Exit))
    {
        Announce(TEXT("Welcome home   /   ") + House.Name);
    }
    else if (!Relocate(House.Approach + FVector(0, 0, 114), House.Facing))
    {
        Travel(Island->Villages[House.Village].Realm);
    }
}

void ARealmExplorer::InteractWithHouse(int32 Index)
{
    const auto& House = Map()->Homes[Index];
    if (Index == HomeIndex)
    {
        RestedSeconds = 120;
        RefreshSpeed();
        Announce(TEXT("Well rested   /   Sprint speed +25% for two minutes"));
        return;
    }

    const int32 Balance = Purse.Quote(PropertyValue(), House.Price);
    if (Balance < 0)
    {
        Announce(FString::Printf(TEXT("Need %d more gold. New capital seals earn 200 each."), -Balance));
        return;
    }
    PendingHouse = Index;
    bSelling = false;
}

void ARealmExplorer::OfferSale()
{
    if (!HasPanel() && HomeIndex != INDEX_NONE && NearbyHome() == HomeIndex)
    {
        PendingHouse = HomeIndex;
        bSelling = true;
    }
}

void ARealmExplorer::CancelDeed()
{
    if (PendingHouse != INDEX_NONE)
    {
        ClosePanels();
        Announce(TEXT("Cancelled. Your deed and gold are unchanged."));
    }
}

void ARealmExplorer::ConfirmDeed()
{
    if (PendingHouse == INDEX_NONE)
    {
        return;
    }
    const int32 Index = PendingHouse;
    const bool bSell = bSelling;
    ClosePanels();
    if (NearbyHome() != Index || bSell != (Index == HomeIndex))
    {
        Announce(TEXT("Return to the house to complete the transfer."));
        return;
    }
    const auto& House = Map()->Homes[Index];
    if (!Purse.Exchange(PropertyValue(), bSell ? 0 : House.Price))
    {
        Announce(TEXT("Insufficient gold."));
        return;
    }

    HomeIndex = bSell ? INDEX_NONE : Index;
    RestedSeconds = 0;
    RefreshSpeed();
    if (bSell)
    {
        Announce(FString::Printf(TEXT("Sold %s   /   +%d gold"), *House.Name, House.Price));
    }
    else
    {
        Announce(House.Name + TEXT(" is your new home. Press H to return."));
    }
    SaveProgress();
}

#if UE_VERSION_NEWER_THAN(5, 8, 0)
bool ARealmController::InputKey(const FInputKeyEventArgs& Params)
#else
bool ARealmController::InputKey(const FInputKeyParams& Params)
#endif
{
    auto* Explorer = Cast<ARealmExplorer>(GetPawn());
    // Pass releases through so keys held while opening the panel can clear.
    // Capture presses before gameplay bindings, including C, E, M, 4 and WASD.
    if (Explorer && Explorer->bShowCreator && Params.Event != IE_Released)
    {
        const FKey& Key = Params.Key;
        const bool bRepeat = Explorer->bRename ? Key == EKeys::BackSpace
            : (Key == EKeys::A || Key == EKeys::D || Key == EKeys::Left || Key == EKeys::Right
                || Key == EKeys::Up || Key == EKeys::Down);
        if (Params.Event == IE_Pressed || (Params.Event == IE_Repeat && bRepeat))
        {
            Explorer->CreatorInput(Params.Key);
        }
        return true;
    }
    return Super::InputKey(Params);
}

void ARealmExplorer::OpenCreator()
{
    if (bShowCreator || !Map() || Map()->Places.Num() != 5)
    {
        return;
    }
    ClosePanels();
    StopJumping();
    Walk();
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    bShowCreator = true;
    Draft = Hero;
    NameError.Reset();
    bReplaceName = true;
    bGeneratedName = false;
    if (!Draft.IsValid())
    {
        Draft = FRealmHero();
        GenerateName();
    }
    bRename = false;
    ChoiceRow = 0;
    PreviewYaw = 0;
    bCloseUp = true;
    DrawLook(true);
}

void ARealmExplorer::DrawLook(bool bSnap)
{
    if (!Studio || !Studio->bReady)
    {
        return;
    }
    FRealmHero& Character = bShowCreator ? Draft : Hero;
    Studio->Resolve(Character.Origin, Character.Portrait, Character.Choices);
    Studio->ApplyLook(Character.Origin, Character.Choices);
    Studio->SetView(bShowCreator ? bCloseUp : true, bShowCreator ? PreviewYaw : -8.0f, bSnap);
}

void ARealmExplorer::UsePreset()
{
    Draft.Choices.Reset();
    DrawLook(false);
}

void ARealmExplorer::ChangeChoice(int32 Step)
{
    using Rules = FRealmIdentityRules;
    if (ChoiceRow == 0)
    {
        Draft.Origin = Rules::Cycle(Draft.Origin, Step, Rules::OriginCount);
        if (bGeneratedName)
        {
            GenerateName();
        }
        UsePreset();
    }
    else if (ChoiceRow == 1)
    {
        Draft.Portrait = Rules::Cycle(Draft.Portrait, Step, Rules::PortraitCount);
        UsePreset();
    }
    else if (Studio && Studio->Features.IsValidIndex(ChoiceRow - 2))
    {
        const int32 Index = ChoiceRow - 2;
        const int32 Count = Studio->Features[Index].Names.Num();
        Draft.Choices[Index] = Rules::Cycle(Draft.Choices[Index], Step, Count);
        DrawLook(false);
    }
}

void ARealmExplorer::GenerateName()
{
    static const TCHAR* First[3][6] = {
        { TEXT("Elara"), TEXT("Rowan"), TEXT("Cora"), TEXT("Alden"), TEXT("Tamsin"), TEXT("Bryn") },
        { TEXT("Saela"), TEXT("Thalen"), TEXT("Neris"), TEXT("Iriel"), TEXT("Orien"), TEXT("Naia") },
        { TEXT("Brunna"), TEXT("Dorin"), TEXT("Hilda"), TEXT("Kelgar"), TEXT("Yrsa"), TEXT("Garrik") }
    };
    static const TCHAR* Last[3][6] = {
        { TEXT("Wren"), TEXT("Foxglove"), TEXT("Vale"), TEXT("Hallow"), TEXT("Hart"), TEXT("Sable") },
        { TEXT("Mistfern"), TEXT("Rosewind"), TEXT("Moonleaf"), TEXT("Ashbough"), TEXT("Dewsong"), TEXT("Lark") },
        { TEXT("Deepmark"), TEXT("Emberhelm"), TEXT("Oathrock"), TEXT("Ironbrook"), TEXT("Goldvein"), TEXT("Flint") }
    };
    const int32 Given = FMath::RandRange(0, 5);
    const int32 Family = FMath::RandRange(0, 5);
    FString Suggestion = FString(First[Draft.Origin][Given]) + TEXT(" ") + Last[Draft.Origin][Family];
    if (Suggestion == Draft.Name)
    {
        Suggestion = FString(First[Draft.Origin][(Given + 1) % 6]) + TEXT(" ") + Last[Draft.Origin][Family];
    }
    Draft.Name = MoveTemp(Suggestion);
    bGeneratedName = true;
    bReplaceName = true;
    NameError.Reset();
}

void ARealmExplorer::CreatorInput(const FKey& Key)
{
    if (!bShowCreator)
    {
        return;
    }
    if (bRename)
    {
        NameInput(Key);
        return;
    }
    if (Key == EKeys::Enter)
    {
        AcceptCharacter();
    }
    else if (Key == EKeys::Zero && Hero.IsValid())
    {
        bShowCreator = false;
        GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        DrawLook(true);
    }
    else if (Key == EKeys::N)
    {
        PriorName = Draft.Name;
        bRename = true;
        bReplaceName = true;
        NameError.Reset();
    }
    else if (Key == EKeys::Tab)
    {
        GenerateName();
    }
    else if (Key == EKeys::Left || Key == EKeys::Right)
    {
        ChangeChoice(Key == EKeys::Left ? -1 : 1);
    }
    else if (Key == EKeys::Up || Key == EKeys::Down)
    {
        const int32 Count = 2 + (Studio ? Studio->Features.Num() : 0);
        ChoiceRow = FRealmIdentityRules::Cycle(ChoiceRow, Key == EKeys::Up ? -1 : 1, Count);
        if (ChoiceRow >= 2)
        {
            // Frame and cloth benefit from a full-length view. Other rows show the head.
            const int32 Feature = ChoiceRow - 2;
            bCloseUp = Feature != 0 && Feature != FRealmIdentityRules::FeatureCount - 1;
            if (Studio)
            {
                Studio->SetView(bCloseUp, PreviewYaw);
            }
        }
    }
    else if (Key == EKeys::A || Key == EKeys::D || Key == EKeys::Z)
    {
        if (Key == EKeys::Z)
        {
            bCloseUp = !bCloseUp;
        }
        else
        {
            PreviewYaw += Key == EKeys::A ? -15.0f : 15.0f;
        }
        if (Studio)
        {
            Studio->SetView(bCloseUp, PreviewYaw);
        }
    }
    else if (Key == EKeys::R && Studio && Studio->bReady)
    {
        for (int32 I = 0; I < Draft.Choices.Num(); ++I)
        {
            Draft.Choices[I] = FMath::RandRange(0, Studio->Features[I].Names.Num() - 1);
        }
        DrawLook(false);
    }
    else if (Key == EKeys::X)
    {
        PreviewYaw = 0;
        UsePreset();
    }
}

void ARealmExplorer::NameInput(const FKey& Key)
{
    if (Key == EKeys::Enter)
    {
        if (!Draft.IsValid())
        {
            NameError = TEXT("Use 2 to 20 characters and end with a letter.");
            return;
        }
        bRename = false;
        NameError.Reset();
        return;
    }
    if (Key == EKeys::Zero)
    {
        Draft.Name = PriorName;
        bRename = false;
        bGeneratedName = false;
        NameError.Reset();
        return;
    }
    if (Key == EKeys::Tab)
    {
        GenerateName();
        return;
    }
    if (Key == EKeys::BackSpace || Key == EKeys::Delete)
    {
        const int32 Keep = Key == EKeys::Delete ? 0 : FMath::Max(Draft.Name.Len() - 1, 0);
        Draft.Name = Draft.Name.Left(Keep);
        bGeneratedName = false;
        bReplaceName = false;
        NameError.Reset();
        return;
    }

    const FString Token = Key.GetFName().ToString();
    TCHAR Next = 0;
    if (Token.Len() == 1 && FRealmIdentityRules::IsLetter(Token[0]))
    {
        const bool bInitial = bReplaceName || Draft.Name.IsEmpty()
            || !FRealmIdentityRules::IsLetter(Draft.Name[Draft.Name.Len()-1]);
        Next = bInitial ? FChar::ToUpper(Token[0]) : FChar::ToLower(Token[0]);
    }
    else if (!bReplaceName && !Draft.Name.IsEmpty()
        && FRealmIdentityRules::IsLetter(Draft.Name[Draft.Name.Len()-1]))
    {
        if (Key == EKeys::SpaceBar) Next = ' ';
        if (Token == TEXT("Hyphen") || Token == TEXT("Underscore")) Next = '-';
        if (Token == TEXT("Apostrophe") || Token == TEXT("Quote")) Next = 39;
    }
    if (Next)
    {
        if (bReplaceName)
        {
            Draft.Name.Reset();
        }
        bReplaceName = false;
        bGeneratedName = false;
        NameError.Reset();
        if (Draft.Name.Len() < FRealmIdentityRules::NameLimit)
        {
            Draft.Name.AppendChar(Next);
        }
    }
}

void ARealmExplorer::AcceptCharacter()
{
    if (!Draft.IsValid())
    {
        NameError = TEXT("Use 2 to 20 characters and end with a letter.");
        return;
    }
    const bool bFirst = !Hero.IsValid();
    Hero = Draft;
    bShowCreator = false;
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    EquipHero();
    if (bFirst)
    {
        StartJourney();
    }
    else
    {
        Announce(TEXT("Character updated   /   ") + Hero.Name);
    }
    SaveProgress();
}

void ARealmExplorer::StartJourney()
{
    if (HomeIndex != INDEX_NONE)
    {
        ReturnHome();
    }
    else if (Hero.IsValid())
    {
        Travel(Hero.Origin);
    }
}
