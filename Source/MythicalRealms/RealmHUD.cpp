#include "RealmHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "RealmGameMode.h"
#include "RealmStudio.h"
#include "RealmWorld.h"

namespace
{
    const FLinearColor Ink(0.008f, 0.014f, 0.018f, 0.84f);
    const FLinearColor Brass(0.89f, 0.61f, 0.23f);
    const FLinearColor Ivory(0.98f, 0.92f, 0.76f);
    const FLinearColor WhiteGold(1.0f, 0.95f, 0.84f);
    const FLinearColor Jade(0.16f, 0.91f, 0.69f);
    const FLinearColor Vermilion(1.0f, 0.30f, 0.18f);
    const FLinearColor Etching(0.65f, 0.45f, 0.22f, 0.64f);
}

void ARealmHUD::Label(const FString& Text, float X, float Y, float Size, FLinearColor Color, float MaxWidth)
{
    if (Text.IsEmpty() || !GEngine)
    {
        return;
    }
    UFont* Font = GEngine->GetLargeFont();
    float Width = 0, Height = 0;
    GetTextSize(Text, Width, Height, Font, 1.0f);
    if (MaxWidth > 0 && Width > 0)
    {
        Size = FMath::Min(Size, MaxWidth * Height / Width);
    }
    const float Scale = Size / FMath::Max(Height, 1.0f);
    const float Left = X - Width * Scale * 0.5f;
    DrawText(Text, FLinearColor::Black, Left + 1, Y - Size*0.5f + 1, Font, Scale);
    DrawText(Text, Color, Left, Y - Size*0.5f, Font, Scale);
}

void ARealmHUD::Diamond(float X, float Y, float Radius, FLinearColor Color, float Weight)
{
    DrawLine(X, Y - Radius, X + Radius, Y, Color, Weight);
    DrawLine(X + Radius, Y, X, Y + Radius, Color, Weight);
    DrawLine(X, Y + Radius, X - Radius, Y, Color, Weight);
    DrawLine(X - Radius, Y, X, Y - Radius, Color, Weight);
}

void ARealmHUD::Frame(float X, float Y, float W, float H, FLinearColor Color)
{
    DrawRect(Ink, X, Y, W, H);
    DrawRect(Color, X, Y, W, Unit);
    DrawRect(Color, X, Y + H, W, Unit);
}

void ARealmHUD::DrawHUD()
{
    Super::DrawHUD();
    const APlayerController* PC = GetOwningPlayerController();
    if (!Canvas || !PC)
    {
        return;
    }
    Wpx = Canvas->ClipX;
    Hpx = Canvas->ClipY;
    Unit = FMath::Max(0.5f, FMath::Min(Wpx / 1200.0f, Hpx / 710.0f));
    const float S = Unit, Mid = Wpx * 0.5f;
    const auto* Explorer = Cast<ARealmExplorer>(PC->GetPawn());
    const auto* Island = Explorer ? Explorer->Map() : nullptr;
    if (!Explorer || !Island)
    {
        return;
    }
    if (!Island->LoadError.IsEmpty() || Island->Places.Num() != 5)
    {
        Label(Island->LoadError, Mid, Hpx*0.5f, 24*S, WhiteGold);
        return;
    }
    if (Explorer->bShowCreator)
    {
        DrawCreator(*Explorer, *Island);
        return;
    }
    const float Yaw = PC->GetControlRotation().Yaw;
    if (Explorer->bShowVillageBook)
    {
        DrawVillageBook(*Explorer, *Island);
        return;
    }
    if (Explorer->PendingHouse != INDEX_NONE)
    {
        DrawTransfer(*Explorer, *Island);
        return;
    }
    if (Explorer->bShowAtlas)
    {
        if (Explorer->TownSheet != INDEX_NONE)
        {
            DrawTownPlan(*Explorer, *Island);
        }
        else
        {
            DrawAtlas(*Explorer, *Island, Yaw);
        }
        return;
    }

    DrawBearing(*Explorer, *Island, Yaw);
    Frame(24*S, 27*S, 345*S, 122*S, Etching);
    DrawModel(*Explorer, 36*S, 39*S, 79*S, 98*S);
    const int32 Region = Island->NearestPlace(Explorer->GetActorLocation());
    const FString Territory = Region == 3 ? FString(TEXT("VEYRATH   /   ENEMY TERRITORY"))
        : Island->Places[Region].Realm.ToUpper();
    Label(Explorer->Hero.Name, 229*S, 50*S, 22*S, Ivory, 194*S);
    Label(TEXT("C"), 348*S, 50*S, 15*S, Brass);
    Label(Territory, 240*S, 76*S, 15*S, Region == 3 ? Vermilion : Brass, 226*S);
    const FString Progress = Explorer->HasSeal(4) ? FString(TEXT("Pact restored"))
        : FString::Printf(TEXT("Realm seals    %d / 4"), Explorer->SealCount());
    Label(Progress, 200*S, 101*S, 16*S, Ivory);
    for (int32 I = 0; I < 4; ++I)
    {
        Diamond((278 + I*16)*S, 101*S, 5*S, Explorer->HasSeal(I) ? Jade : Brass, 2*S);
    }

    const FString Funds = FString::Printf(TEXT("%d gold   /   %s"), Explorer->Purse.Gold,
        Explorer->HomeIndex == INDEX_NONE ? TEXT("V  Find a home") : TEXT("H  Return home"));
    Label(Funds, 240*S, 126*S, 16*S, Ivory, 224*S);
    if (Explorer->RestedSeconds > 0)
    {
        Label(FString::Printf(TEXT("Well rested   %d s   /   +25%% sprint"), FMath::CeilToInt(Explorer->RestedSeconds)),
            194*S, 169*S, 16*S, Jade);
    }
    const FVector Position = Explorer->GetActorLocation();
    const FVector2D PlayerXY(Position.Y/100.0, -Position.X/100.0);
    const FRealmLandmark* Nearby = nullptr;
    double Range = 15.0;
    for (const FRealmLandmark& Mark : Island->Landmarks)
    {
        const double Distance = (Mark.Position - PlayerXY).Size();
        if (Distance < Range)
        {
            Range = Distance;
            Nearby = &Mark;
        }
    }
    const int32 HouseIndex = Explorer->NearbyHome();
    const FRealmVillage* Settlement = nullptr;
    for (const auto& Village : Island->Villages)
    {
        if ((Position - Village.Center).Size2D() < 5400)
        {
            Settlement = &Village;
            break;
        }
    }
    if (Settlement)
    {
        Frame(Wpx - 282*S, 27*S, 258*S, 76*S, Etching);
        Label(Settlement->Name, Wpx - 153*S, 50*S, 20*S, Ivory);
        Label(Settlement->Feature, Wpx - 153*S, 79*S, 16*S, Brass);
    }
    else if (Nearby)
    {
        Frame(Wpx - 282*S, 27*S, 258*S, 76*S, Etching);
        Label(Nearby->Name, Wpx - 153*S, 50*S, 20*S, Ivory);
        Label(FString::Printf(TEXT("%d m away"), FMath::RoundToInt32(Range)), Wpx - 153*S, 79*S, 16*S, Brass);
    }
    const int32 Shrine = Explorer->NearbyShrine();
    DrawRect(Ivory, Mid - 1.5f*S, Hpx*0.5f - 1.5f*S, 3*S, 3*S);
    if (HouseIndex != INDEX_NONE)
    {
        const auto& House = Island->Homes[HouseIndex];
        const bool bOwned = HouseIndex == Explorer->HomeIndex;
        Frame(Mid - 238*S, Hpx*0.73f - 29*S, 476*S, 58*S, bOwned ? Jade : Etching);
        Label(House.Name, Mid, Hpx*0.73f - 12*S, 20*S, Ivory);
        const FString Prompt = bOwned ? FString(TEXT("Your home       E   Rest       X   Sell"))
            : FString::Printf(TEXT("%d gold       E   Review deed       Walk in to tour"), House.Price);
        Label(Prompt, Mid, Hpx*0.73f + 12*S, 17*S, bOwned ? Jade : Brass);
    }
    else if (Shrine != INDEX_NONE && !Explorer->HasSeal(Shrine))
    {
        FString Prompt;
        if (Shrine < 4)
        {
            Prompt = TEXT("[ E ]    Attune the ") + Island->Places[Shrine].Realm + TEXT(" seal");
        }
        else
        {
            Prompt = Explorer->SealCount() == 4 ? TEXT("[ E ]    Restore the pact") : TEXT("Four realm seals required");
        }
        Frame(Mid - 190*S, Hpx*0.73f - 19*S, 380*S, 38*S, Etching);
        Label(Prompt, Mid, Hpx*0.73f, 21*S, Ivory);
    }
    if (!Explorer->Notice.IsEmpty())
    {
        Label(Explorer->Notice, Mid, 158*S, 25*S, WhiteGold);
    }
    const FString Controls = TEXT("WASD   Move     Shift   Sprint     Space   Jump     E   Interact     M   Map     V   Villages     R   Return     C   Character");
    Frame(Mid - 434*S, Hpx - 58*S, 868*S, 33*S, Etching);
    Label(Controls, Mid, Hpx - 41*S, 16*S, Ivory);
    if (Island->bMissingMaterial)
    {
        Label(TEXT("Open this project in the editor once to build M_Realm."), Mid, Hpx - 92*S, 18*S, Brass);
    }
}

void ARealmHUD::DrawBearing(const ARealmExplorer& Explorer, const ARealmWorld& Island, float Yaw)
{
    const float S = Unit, Mid = Wpx * 0.5f;
    const float Span = 188*S;
    DrawLine(Mid - Span, 53*S, Mid + Span, 53*S, Etching, 1.5f*S);
    const TCHAR* Points[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"),
                              TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW") };
    for (int32 I = 0; I < 24; ++I)
    {
        const float Offset = FMath::FindDeltaAngleDegrees(Yaw, I * 15.0f);
        if (FMath::Abs(Offset) > 47)
        {
            continue;
        }
        const float X = Mid + Offset * Span / 47;
        DrawLine(X, 49*S, X, 57*S, Etching, S);
        if (I % 3 == 0)
        {
            Label(Points[I/3], X, 35*S, 17*S, WhiteGold);
        }
    }
    Diamond(Mid, 53*S, 4*S, Ivory, 1.5f*S);
    const int32 Objective = Explorer.NextObjective();
    if (Objective != INDEX_NONE)
    {
        const auto& Place = Island.Places[Objective];
        const FVector Delta = Place.Center - Explorer.GetActorLocation();
        const float Heading = Delta.Rotation().Yaw;
        const float Offset = FMath::FindDeltaAngleDegrees(Yaw, Heading);
        const float X = Mid + FMath::Clamp(Offset, -47.0f, 47.0f) * Span / 47;
        Diamond(X, 53*S, 9*S, Brass, 3*S);
        const FString Target = FString::Printf(TEXT("%s    /    %d m"), *Place.Town, FMath::RoundToInt32(Delta.Size2D()/100.0));
        Label(Target, Mid, 80*S, 19*S, Brass);
    }
}

void ARealmHUD::DrawAtlas(const ARealmExplorer& Explorer, const ARealmWorld& Island, float Yaw)
{
    if (!bTriedSurvey)
    {
        Survey = FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir() / TEXT("WorldData/terrain.png"));
        bTriedSurvey = true;
    }
    const float S = Unit;
    const float Side = FMath::Min(Wpx - 450*S, Hpx - 112*S);
    const float Left = (Wpx - Side)*0.5f;
    const float Top = (Hpx - Side)*0.5f - 4*S;
    const float Mid = Wpx*0.5f;
    DrawRect(FLinearColor(0.004f, 0.01f, 0.016f, 0.94f), 0, 0, Wpx, Hpx);
    Label(TEXT("M Y T H I C A L     R E A L M S"), Mid, Top - 26*S, 21*S, Brass);
    DrawRect(Etching, Left - 2*S, Top - 2*S, Side + 4*S, Side + 4*S);
    DrawRect(Ink, Left, Top, Side, Side);
    if (Survey)
    {
        DrawTexture(Survey.Get(), Left, Top, Side, Side, 0, 0, 1, 1, FLinearColor(0.74f, 0.73f, 0.67f));
    }
    const auto ProjectMap = [Left, Top, Side](double East, double South)
    {
        return FVector2D(Left + Side*(0.5 + East/2048.0), Top + Side*(0.5 + South/2048.0));
    };

    for (const auto& Road : Island.Roads)
    {
        for (int32 I = 1; I < Road.Num(); ++I)
        {
            const FVector2D A = ProjectMap(Road[I-1].X, Road[I-1].Y);
            const FVector2D B = ProjectMap(Road[I].X, Road[I].Y);
            DrawLine(A.X, A.Y, B.X, B.Y, Ivory, 1.8f*S);
        }
    }

    const int32 Target = Explorer.NextObjective();
    for (int32 I = 0; I < 5; ++I)
    {
        const auto& Place = Island.Places[I];
        const FVector2D P = ProjectMap(Place.Center.Y/100.0, -Place.Center.X/100.0);
        const FLinearColor Tint = Explorer.HasSeal(I) ? Jade : Brass;
        Diamond(P.X, P.Y, 10*S, FLinearColor::Black, 5*S);
        Diamond(P.X, P.Y, 10*S, Tint, 3*S);
        if (I == Target)
        {
            Diamond(P.X, P.Y, 15*S, Ivory, 1.5f*S);
        }
        const float Y = P.Y - 40*S;
        Frame(P.X - 74*S, Y - 21*S, 148*S, 42*S, Tint);
        Label(FString::Printf(TEXT("%d   %s"), I + 1, *Place.Town), P.X, Y - 8*S, 18*S, WhiteGold);
        const FString Territory = I == 3 ? FString(TEXT("Veyrath / Enemy")) : Place.Realm;
        Label(Territory, P.X, Y + 9*S, 15*S, I == 3 ? Vermilion : Tint);
    }
    for (int32 I = 0; I < Island.Villages.Num(); ++I)
    {
        const auto& Village = Island.Villages[I];
        const FVector2D Spot = ProjectMap(Village.Center.Y/100.0, -Village.Center.X/100.0);
        const FLinearColor Tint = Village.Homes.Contains(Explorer.HomeIndex) ? Jade : Ivory;
        const FString Key = FString::FromInt(I+1);
        DrawRect(Ink, Spot.X - 10*S, Spot.Y - 9*S, 20*S, 18*S);
        DrawLine(Spot.X - 11*S, Spot.Y - 8*S, Spot.X, Spot.Y - 14*S, Tint, 2*S);
        DrawLine(Spot.X, Spot.Y - 14*S, Spot.X + 11*S, Spot.Y - 8*S, Tint, 2*S);
        Label(Key, Spot.X, Spot.Y, 14*S, Tint);
        const float LegendX = I < 6 ? Left*0.5f : Wpx - Left*0.5f;
        const float LegendY = Top + Side * (0.125f + (I%6)*0.15f);
        Label(Key + TEXT("    ") + Village.Name, LegendX, LegendY, 19*S, Tint);
        const FString Territory = Village.Realm == 3 ? FString(TEXT("Veyrath / Enemy")) : Island.Places[Village.Realm].Realm;
        Label(Territory, LegendX, LegendY + 21*S, 15*S, Village.Realm == 3 ? Vermilion : Brass);
    }
    const FVector Position = Explorer.GetActorLocation();
    const FVector2D P = ProjectMap(Position.Y/100.0, -Position.X/100.0);
    const float Heading = FMath::DegreesToRadians(Yaw);
    const FVector2D Forward(FMath::Sin(Heading), -FMath::Cos(Heading));
    const FVector2D Right(-Forward.Y, Forward.X);
    const FVector2D Nose = P + Forward * (12*S);
    const FVector2D Port = P - Forward * (5*S) - Right * (7*S);
    const FVector2D Starboard = P - Forward * (5*S) + Right * (7*S);
    DrawLine(Nose.X, Nose.Y, Port.X, Port.Y, FLinearColor::Black, 6*S);
    DrawLine(Nose.X, Nose.Y, Starboard.X, Starboard.Y, FLinearColor::Black, 6*S);
    DrawLine(Nose.X, Nose.Y, Port.X, Port.Y, WhiteGold, 3*S);
    DrawLine(Nose.X, Nose.Y, Starboard.X, Starboard.Y, WhiteGold, 3*S);

    const FString Tip = Explorer.HasSeal(4)
        ? FString(TEXT("Pact restored     /     Backspace    Begin a new journey"))
        : FString::Printf(TEXT("%d / 4 realm seals     /     Attune each shrine, then return to Meridian"), Explorer.SealCount());
    Label(Tip, Mid, Top + Side + 17*S, 16*S, WhiteGold);
    Label(TEXT("1 - 5   Capitals and Meridian        V   Villages        Q   Town plans        M   Close map"), Mid, Top + Side + 41*S, 16*S, Brass);
}

void ARealmHUD::DrawTownPlan(const ARealmExplorer& Explorer, const ARealmWorld& Island)
{
    const auto& Place = Island.Places[Explorer.TownSheet];
    const FVector2D Center(Place.Center.Y/100.0, -Place.Center.X/100.0);
    const float S = Unit;
    const float Side = FMath::Min(Wpx - 510*S, Hpx - 112*S);
    const float Scale = Side / 182.0f;
    const float Left = (Wpx - Side)*0.5f;
    const float Top = (Hpx - Side)*0.5f;
    const FVector2D Mid(Wpx*0.5f, Hpx*0.5f);

    DrawRect(FLinearColor(0.004f, 0.01f, 0.016f, 0.97f), 0, 0, Wpx, Hpx);
    const FString Territory = Explorer.TownSheet == 3 ? FString(TEXT("Veyrath / Enemy territory")) : Place.Realm;
    Label(Place.Town.ToUpper() + TEXT("    /    ") + Territory, Mid.X, Top - 28*S, 23*S,
        Explorer.TownSheet == 3 ? Vermilion : Brass);
    Frame(Left, Top, Side, Side, Etching);
    for (int32 I = -4; I <= 4; ++I)
    {
        const float Offset = 20 * I * Scale;
        const FLinearColor Grid(0.16f, 0.22f, 0.21f, 0.41f);
        DrawLine(Mid.X + Offset, Top, Mid.X + Offset, Top + Side, Grid, S);
        DrawLine(Left, Mid.Y + Offset, Left + Side, Mid.Y + Offset, Grid, S);
    }
    for (const auto& Block : Island.Footprints)
    {
        if ((Block.Position - Center).Size() > 90)
        {
            continue;
        }
        const FVector2D P = Mid + (Block.Position - Center)*Scale;
        const FVector2D A = Block.HalfWidth * Scale;
        const FVector2D B = Block.HalfDepth * Scale;
        const FVector2D Corners[] = { P - A - B, P + A - B, P + A + B, P - A + B };
        for (int32 K = 0; K < 4; ++K)
        {
            const FVector2D From = Corners[K], To = Corners[(K+1) % 4];
            DrawLine(From.X, From.Y, To.X, To.Y, Etching, 1.6f*S);
        }
    }

    TArray<const FRealmLandmark*> Entries;
    for (const auto& Mark : Island.Landmarks)
    {
        if ((Mark.Position - Center).Size() <= 90)
        {
            Entries.Add(&Mark);
        }
    }
    const int32 Split = (Entries.Num() + 1) / 2;
    const float RowStep = Side / FMath::Max(Split, 1);
    for (int32 I = 0; I < Entries.Num(); ++I)
    {
        const FRealmLandmark& Entry = *Entries[I];
        const FVector2D P = Mid + (Entry.Position - Center)*Scale;
        Label(FString::FromInt(I + 1), P.X, P.Y, 15*S, Ivory);
        const float X = I < Split ? Left*0.5f : Wpx - Left*0.5f;
        const float Y = Top + RowStep*((I % Split) + 0.5f);
        Label(FString::Printf(TEXT("%02d    %s"), I + 1, *Entry.Name), X, Y, 17*S, Ivory);
    }
    Diamond(Mid.X, Mid.Y, 9*S, Brass, 3*S);
    const FVector Location = Explorer.GetActorLocation();
    const FVector2D Delta = FVector2D(Location.Y/100.0, -Location.X/100.0) - Center;
    if (Delta.Size() < 89)
    {
        const FVector2D P = Mid + Delta*Scale;
        Diamond(P.X, P.Y, 5*S, Jade, 4*S);
    }
    const FString Help = FString::Printf(TEXT("Q    Next town          %d    Travel here          M    Close map"), Explorer.TownSheet + 1);
    Label(Help, Mid.X, Top + Side + 27*S, 17*S, Brass);
}

void ARealmHUD::DrawVillageBook(const ARealmExplorer& Explorer, const ARealmWorld& Island)
{
    const float S = Unit, Mid = Wpx*0.5f, Top = Hpx*0.5f - 310*S;
    const float ListX = Mid - 342*S, DetailX = Mid + 174*S;
    const auto& Village = Island.Villages[Explorer.VillageIndex];
    DrawRect(FLinearColor(0.004f, 0.01f, 0.016f, 0.95f), 0, 0, Wpx, Hpx);
    Label(TEXT("V I L L A G E    D I R E C T O R Y"), Mid, Top + 16*S, 25*S, Brass);
    Frame(ListX - 154*S, Top + 62*S, 308*S, 480*S, Etching);
    Frame(DetailX - 322*S, Top + 62*S, 644*S, 480*S, Etching);
    for (int32 I = 0; I < Island.Villages.Num(); ++I)
    {
        const auto& Row = Island.Villages[I];
        const float Y = Top + (93 + I*38)*S;
        if (I == Explorer.VillageIndex)
        {
            DrawRect(FLinearColor(0.24f, 0.13f, 0.04f, 0.75f), ListX - 148*S, Y - 17*S, 296*S, 34*S);
        }
        Label(FString::Printf(TEXT("%02d    %s"), I + 1, *Row.Name), ListX, Y, 19*S,
            Row.Homes.Contains(Explorer.HomeIndex) ? Jade : Ivory);
    }
    const auto& Selection = Island.Homes[Village.Homes[Explorer.ListingIndex]];
    const int32 PortraitId = Village.Realm * 6 + Selection.Tier * 2 + Selection.Variant;
    if (!HomePortraits.Contains(PortraitId))
    {
        const FString RelativePath = FString::Printf(TEXT("WorldData/Previews/%d-%d-%d.jpg"),
            Village.Realm, Selection.Tier, Selection.Variant);
        HomePortraits.Add(PortraitId, FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir() / RelativePath));
    }
    UTexture2D* Picture = HomePortraits.FindChecked(PortraitId).Get();
    const float HeaderX = Picture ? DetailX + 120*S : DetailX;
    if (Picture)
    {
        DrawRect(Brass, DetailX - 301*S, Top + 76*S, 248*S, 166*S);
        DrawTexture(Picture, DetailX - 300*S, Top + 77*S, 246*S, 164*S, 0, 0, 1, 1);
    }
    const FString Territory = Village.Realm == 3 ? FString(TEXT("VEYRATH   /   ENEMY TERRITORY"))
        : Island.Places[Village.Realm].Realm.ToUpper();
    Label(Territory, HeaderX, Top + 100*S, 16*S, Village.Realm == 3 ? Vermilion : Brass);
    Label(Village.Name, HeaderX, Top + 137*S, 27*S, WhiteGold);
    Label(Village.Feature, HeaderX, Top + 169*S, 17*S, Ivory);
    Label(Selection.Name, HeaderX, Top + 217*S, 22*S, Brass);
    for (int32 I = 0; I < Village.Homes.Num(); ++I)
    {
        const int32 Index = Village.Homes[I];
        const auto& House = Island.Homes[Index];
        const float Y = Top + (268 + I*32)*S;
        const bool bOwner = Index == Explorer.HomeIndex;
        if (I == Explorer.ListingIndex)
        {
            DrawRect(FLinearColor(0.24f, 0.13f, 0.04f, 0.75f), DetailX - 300*S, Y - 15*S, 600*S, 30*S);
        }
        const int32 Balance = Explorer.Purse.Quote(Explorer.PropertyValue(), House.Price);
        const FString Status = bOwner ? FString(TEXT("Your home")) : (Balance >= 0 ? FString(TEXT("Available"))
            : FString::Printf(TEXT("Need %d more"), -Balance));
        Label(House.Name, DetailX - 166*S, Y, 19*S, bOwner ? Jade : Ivory);
        Label(FString::Printf(TEXT("%d gold"), House.Price), DetailX + 32*S, Y, 18*S, Brass);
        Label(Status, DetailX + 192*S, Y, 17*S, bOwner ? Jade : Ivory);
    }
    Label(FString::Printf(TEXT("%d gold on hand     /     %d gold in deed credit"),
        Explorer.Purse.Gold, Explorer.PropertyValue()), DetailX, Top + 465*S, 18*S, Brass);
    Label(TEXT("Tour any house. Press E at the entrance to review a deed."), DetailX, Top + 492*S, 16*S, Ivory);
    Label(TEXT("Each new capital seal pays 200 gold once."), DetailX, Top + 517*S, 16*S, Ivory);
    Label(TEXT("Up / Down   Village       Left / Right   House       Enter   Visit       H   Home       V   Close"),
        Mid, Top + 584*S, 19*S, WhiteGold);
}

void ARealmHUD::DrawTransfer(const ARealmExplorer& Explorer, const ARealmWorld& Island)
{
    const auto& House = Island.Homes[Explorer.PendingHouse];
    const float S = Unit, Mid = Wpx*0.5f, Y = Hpx*0.5f;
    const bool bSell = Explorer.bSelling;
    const bool bSwap = !bSell && Explorer.HomeIndex != INDEX_NONE;
    const int32 Cost = bSell ? 0 : House.Price;
    const int32 Credit = Explorer.PropertyValue();
    DrawRect(FLinearColor(0.004f, 0.01f, 0.016f, 0.45f), 0, 0, Wpx, Hpx);
    Frame(Mid - 314*S, Y - 169*S, 628*S, 338*S, Brass);
    Label(bSell ? TEXT("SELL HOME") : (bSwap ? TEXT("EXCHANGE HOMES") : TEXT("BUY HOME")),
        Mid, Y - 134*S, 19*S, Brass);
    Label(House.Name + TEXT("    /    ") + Island.Villages[House.Village].Name, Mid, Y - 95*S, 25*S, Ivory);
    if (bSwap)
    {
        Label(TEXT("Release your deed to ") + Island.Homes[Explorer.HomeIndex].Name,
            Mid, Y - 51*S, 18*S, Ivory);
    }
    else
    {
        Label(bSell ? TEXT("You will return to nearby shrines when you respawn.")
            : TEXT("This house becomes your home and respawn point."), Mid, Y - 51*S, 18*S, Ivory);
    }
    Label(FString::Printf(TEXT("%d gold     +     %d credit     -     %d price"),
        Explorer.Purse.Gold, Credit, Cost), Mid, Y - 6*S, 20*S, Ivory);
    Label(FString::Printf(TEXT("%d gold remaining"), Explorer.Purse.Quote(Credit, Cost)), Mid, Y + 34*S, 21*S, Jade);
    Label(TEXT("Y    Confirm             N    Cancel"), Mid, Y + 110*S, 21*S, Brass);
}

void ARealmHUD::DrawModel(const ARealmExplorer& Explorer, float X, float Y, float W, float H)
{
    DrawRect(Brass, X - Unit, Y - Unit, W + 2*Unit, H + 2*Unit);
    const auto* Studio = Explorer.Studio.Get();
    if (!Studio || !Studio->bReady || !Studio->Picture)
    {
        DrawRect(Ink, X, Y, W, H);
        Label(TEXT("3D preview unavailable"), X+W/2, Y+H/2, 20*Unit, Ivory, 0.9f*W);
        return;
    }
    const float CropWidth = FMath::Min(1.0f, W/H);
    const float CropHeight = FMath::Min(1.0f, H/W);
    DrawTexture(Studio->Picture.Get(), X, Y, W, H, (1-CropWidth)/2, (1-CropHeight)/2,
        CropWidth, CropHeight, FLinearColor::White, BLEND_Opaque);
}

void ARealmHUD::DrawCreator(const ARealmExplorer& Explorer, const ARealmWorld& Island)
{
    const auto& Draft = Explorer.Draft;
    const auto& Origin = Island.Places[Draft.Origin];
    const bool bEdit = Explorer.Hero.IsValid();
    const float S = FMath::Min(Wpx/1200.0f, Hpx/710.0f);
    const float X = Wpx*0.5f - 600*S, Y = Hpx*0.5f - 355*S;
    const float Art = X + 296*S, Panel = X + 839*S;
    const TCHAR* Peoples[] = { TEXT("Human"), TEXT("Elf"), TEXT("Dwarf") };
    const FLinearColor Heraldry[] = {
        FLinearColor(0.17f, 0.073f, 0.023f), FLinearColor(0.026f, 0.119f, 0.096f),
        FLinearColor(0.038f, 0.072f, 0.13f)
    };
    const FLinearColor Ground(0.006f, 0.012f, 0.017f);
    DrawRect(Ground, 0, 0, Wpx, Hpx);
    if (!bTriedBackdrop)
    {
        bTriedBackdrop = true;
        CreatorBackdrop = FImageUtils::ImportFileAsTexture2D(
            FPaths::ProjectContentDir() / TEXT("WorldData/Heroes/valley.jpg"));
    }
    if (CreatorBackdrop && CreatorBackdrop->GetSizeY() > 0 && Wpx > 0 && Hpx > 0)
    {
        const float Aspect = float(CreatorBackdrop->GetSizeX()) / float(CreatorBackdrop->GetSizeY());
        const float U = FMath::Min(1.0f, Wpx / (Hpx*Aspect));
        const float V = FMath::Min(1.0f, Hpx*Aspect / Wpx);
        DrawTexture(CreatorBackdrop.Get(), 0, 0, Wpx, Hpx, (1-U)/2, (1-V)/2, U, V);
    }
    DrawRect(FLinearColor(0.006f, 0.013f, 0.019f, 0.73f), X + 45*S, Y + 33*S, 1110*S, 644*S);
    DrawRect(Etching, X + 45*S, Y + 33*S, 1110*S, S);
    DrawRect(Etching, X + 45*S, Y + 677*S, 1110*S, S);

    const auto* Studio = Explorer.Studio.Get();
    DrawModel(Explorer, Art - 211*S, Y + 64*S, 422*S, 514*S);
    for (int32 Side : { -1, 1 })
    {
        const float Edge = Art + Side*220*S;
        DrawLine(Edge, Y + 56*S, Edge, Y + 586*S, Etching, S);
        for (int32 Corner : { 56, 586 })
        {
            DrawLine(Edge, Y + Corner*S, Edge - Side*55*S, Y + Corner*S, Etching, S);
            Diamond(Edge, Y + Corner*S, 5*S, Brass, 1.6f*S);
        }
    }
    Label(Origin.Town.ToUpper() + TEXT("   /   ") + Origin.Realm.ToUpper(),
        Art, Y + 609*S, 19*S, Brass);
    Label(Explorer.bCloseUp ? TEXT("A / D    Rotate           Z    Full body") : TEXT("A / D    Rotate           Z    Face"),
        Art, Y + 644*S, 18*S, Ivory);

    Label(bEdit ? TEXT("Edit character") : TEXT("Create your character"), Panel, Y + 66*S, 30*S, WhiteGold);
    Frame(Panel - 279*S, Y + 94*S, 558*S, 40*S, Explorer.bRename ? Jade : Etching);
    Label(TEXT("NAME"), Panel - 214*S, Y + 114*S, 15*S, Brass);
    Label(Draft.Name + (Explorer.bRename ? TEXT("_") : TEXT("")), Panel, Y + 114*S, 22*S,
        Explorer.bRename ? Jade : Ivory, 315*S);
    Label(Explorer.bRename ? TEXT("Editing") : TEXT("N   Edit"), Panel + 215*S, Y + 114*S, 16*S, Ivory);

    const int32 Rows = 2 + (Studio && Studio->bReady && Draft.Choices.Num() == Studio->Features.Num() ? Studio->Features.Num() : 0);
    for (int32 I = 0; I < Rows; ++I)
    {
        const bool bSelected = !Explorer.bRename && Explorer.ChoiceRow == I;
        const float RowY = Y + (163 + 31*I)*S;
        FString Title, Value;
        int32 Current = 0;
        int32 Count = 3;
        if (I == 0)
        {
            Title = TEXT("Ancestry");
            Current = Draft.Origin;
            Value = Peoples[Current];
        }
        else if (I == 1)
        {
            Title = TEXT("Base preset");
            Current = Draft.Portrait;
            Value = FString::Printf(TEXT("Preset %d"), Current+1);
        }
        else
        {
            const auto& Feature = Studio->Features[I-2];
            Current = Draft.Choices[I-2];
            Title = Feature.Label;
            Value = Feature.Names[Current];
            Count = Feature.Names.Num();
        }
        const FLinearColor RowColor = bSelected ? Heraldry[Draft.Origin]
            : FLinearColor(0.003f, 0.009f, 0.012f, I%2 == 0 ? 0.66f : 0.38f);
        DrawRect(RowColor, Panel - 279*S, RowY - 15*S, 558*S, 30*S);
        if (bSelected)
        {
            DrawRect(Brass, Panel - 279*S, RowY - 15*S, 3*S, 30*S);
            Diamond(Panel - 258*S, RowY, 5*S, Brass, 1.5f*S);
        }
        Label(Title, Panel - 180*S, RowY, 17*S, bSelected ? WhiteGold : Ivory, 130*S);
        if (I >= 2 && !Studio->Features[I-2].Colors.IsEmpty())
        {
            const auto& Colors = Studio->Features[I-2].Colors;
            for (int32 J = 0; J < Count; ++J)
            {
                const float SwatchX = Panel + (J - (Count-1)*0.5f)*19*S - 27*S;
                if (J == Current)
                {
                    DrawRect(WhiteGold, SwatchX - 8*S, RowY - 8*S, 16*S, 16*S);
                }
                DrawRect(Colors[J], SwatchX - 6*S, RowY - 6*S, 12*S, 12*S);
            }
        }
        else
        {
            for (int32 J = 0; J < Count; ++J)
            {
                const float DotX = Panel + (J - (Count-1)*0.5f)*20*S - 27*S;
                Diamond(DotX, RowY, 4*S, J == Current ? WhiteGold : Etching, (J == Current ? 3 : 1)*S);
            }
        }
        Label(Value, Panel + 153*S, RowY, 18*S, bSelected ? WhiteGold : Brass, 154*S);
        if (bSelected)
        {
            Label(TEXT("<"), Panel + 62*S, RowY, 19*S, Brass);
            Label(TEXT(">"), Panel + 248*S, RowY, 19*S, Brass);
        }
    }
    if (!Studio || !Studio->bReady)
    {
        Label(TEXT("Check WorldData/Avatar/parts.json and parts.bin"), Panel, Y + 366*S, 17*S, Vermilion);
    }
    if (Explorer.bRename)
    {
        Label(Explorer.NameError.IsEmpty() ? FString(TEXT("Use 2 to 20 letters with spaces, apostrophes or hyphens."))
            : Explorer.NameError, Panel, Y + 546*S, 17*S, Explorer.NameError.IsEmpty() ? Ivory : Vermilion);
        Label(TEXT("Tab    Suggest name       Enter    Use name       0    Cancel"), Panel, Y + 591*S, 19*S, Jade);
    }
    else
    {
        Label(TEXT("Up / Down    Select feature         Left / Right    Change"), Panel, Y + 538*S, 17*S, Ivory);
        Label(TEXT("R    Randomize       X    Reset preset       Tab    Suggest name"), Panel, Y + 568*S, 16*S, Ivory);
        DrawRect(Heraldry[Draft.Origin], Panel - 190*S, Y + 593*S, 380*S, 42*S);
        DrawRect(Brass, Panel - 190*S, Y + 634*S, 380*S, 2*S);
        Label(bEdit ? TEXT("ENTER     Save changes") : TEXT("ENTER     Begin journey"),
            Panel, Y + 614*S, 21*S, WhiteGold);
        if (Explorer.ChoiceRow == 10 && Draft.Choices.IsValidIndex(7) && Draft.Choices[7] == 0)
        {
            Label(TEXT("Choose a face paint pattern to see its color."), Panel, Y + 654*S, 15*S, Ivory);
        }
        else if (bEdit)
        {
            Label(TEXT("0    Discard edits"), Panel, Y + 654*S, 15*S, Ivory);
        }
    }
}
