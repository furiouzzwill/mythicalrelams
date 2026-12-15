#include "RealmWorld.h"

#include "CollisionQueryParams.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Materials/Material.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/Archive.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    struct FRealmVertex
    {
        float X, Y, Z;
        uint8 R, G, B, A;
    };
    static_assert(sizeof(FRealmVertex) == 16, "world.bin requires packed XYZ + RGBA8");

    template<class T>
    T* MakeLayer(ARealmWorld* Owner, TArray<TObjectPtr<USceneComponent>>& Layers)
    {
        T* Layer = NewObject<T>(Owner, NAME_None, RF_Transient);
        Layer->SetupAttachment(Owner->GetRootComponent());
        Layers.Add(Layer);
        return Layer;
    }
}

ARealmWorld::ARealmWorld()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("RealmOrigin")));
    GetRootComponent()->SetMobility(EComponentMobility::Static);
}

void ARealmWorld::ClearPreview()
{
    for (USceneComponent* Layer : Generated)
    {
        if (IsValid(Layer))
        {
            Layer->DestroyComponent();
        }
    }
    Generated.Reset();
    Places.Reset();
    Roads.Reset();
    Villages.Reset();
    Homes.Reset();
    Landmarks.Reset();
    Footprints.Reset();
    LoadError.Reset();
}

void ARealmWorld::BuildPreview()
{
    ClearPreview();
    const FString Directory = FPaths::ProjectContentDir() / TEXT("WorldData");
    UMaterialInterface* Tint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/M_Realm.M_Realm"));
    bMissingMaterial = !Tint;
    if (!Tint)
    {
        Tint = UMaterial::GetDefaultMaterial(MD_Surface);
    }

    if (!ReadAtlas(Directory / TEXT("places.json")))
    {
        LoadError = TEXT("Check Content/WorldData/places.json");
    }
    else if (!ReadGeometry(Directory / TEXT("world.bin"), Tint))
    {
        LoadError = TEXT("Check Content/WorldData/world.bin");
    }
    if (!LoadError.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("Mythical Realms | %s"), *LoadError);
        Places.Reset();
        return;
    }
    CreateDaylight();
}

bool ARealmWorld::ReadAtlas(const FString& Path)
{
    FString Raw;
    if (!FFileHelper::LoadFileToString(Raw, *Path))
    {
        return false;
    }
    TSharedPtr<FJsonObject> Data;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Raw);
    const TArray<TSharedPtr<FJsonValue>>* Anchors = nullptr;
    if (!FJsonSerializer::Deserialize(Reader, Data) || !Data.IsValid()
        || !Data->TryGetArrayField(TEXT("places"), Anchors) || Anchors->Num() != 5)
    {
        return false;
    }
    for (const auto& Anchor : *Anchors)
    {
        const TSharedPtr<FJsonObject> Row = Anchor->AsObject();
        FRealmPlace Place;
        double East = 0, South = 0, Height = 0;
        if (!Row.IsValid() || !Row->TryGetStringField(TEXT("name"), Place.Town)
            || !Row->TryGetStringField(TEXT("realm"), Place.Realm)
            || !Row->TryGetNumberField(TEXT("x"), East)
            || !Row->TryGetNumberField(TEXT("y"), South)
            || !Row->TryGetNumberField(TEXT("z"), Height))
        {
            return false;
        }
        Place.Center = ToUnreal(East, South, Height);
        Places.Add(MoveTemp(Place));
    }
    const TArray<TSharedPtr<FJsonValue>>* Labels = nullptr;
    if (Data->TryGetArrayField(TEXT("labels"), Labels))
    {
        for (const auto& Item : *Labels)
        {
            const auto& Fields = Item->AsArray();
            if (Fields.Num() == 3)
            {
                FRealmLandmark& Landmark = Landmarks.AddDefaulted_GetRef();
                Landmark.Name = Fields[0]->AsString();
                Landmark.Position = FVector2D(Fields[1]->AsNumber(), Fields[2]->AsNumber());
            }
        }
    }
    const TArray<TSharedPtr<FJsonValue>>* Blocks = nullptr;
    if (Data->TryGetArrayField(TEXT("blocks"), Blocks))
    {
        for (const auto& Item : *Blocks)
        {
            const auto& Fields = Item->AsArray();
            if (Fields.Num() == 5)
            {
                FRealmFootprint& Block = Footprints.AddDefaulted_GetRef();
                Block.Position = FVector2D(Fields[0]->AsNumber(), Fields[1]->AsNumber());
                const double Angle = Fields[4]->AsNumber();
                const FVector2D Axis(FMath::Cos(Angle), FMath::Sin(Angle));
                Block.HalfWidth = Axis * (Fields[2]->AsNumber() * 0.5);
                Block.HalfDepth = FVector2D(-Axis.Y, Axis.X) * (Fields[3]->AsNumber() * 0.5);
            }
        }
    }
    const TArray<TSharedPtr<FJsonValue>>* Paths = nullptr;
    if (Data->TryGetArrayField(TEXT("roads"), Paths))
    {
        for (const auto& Line : *Paths)
        {
            TArray<FVector2D>& Road = Roads.AddDefaulted_GetRef();
            for (const auto& Point : Line->AsArray())
            {
                const auto& Pair = Point->AsArray();
                if (Pair.Num() >= 2)
                {
                    Road.Emplace(Pair[0]->AsNumber(), Pair[1]->AsNumber());
                }
            }
        }
    }
    return ReadVillages(Data);
}

bool ARealmWorld::ReadVillages(const TSharedPtr<FJsonObject>& Data)
{
    const TArray<TSharedPtr<FJsonValue>>* Settlements = nullptr;
    const TArray<TSharedPtr<FJsonValue>>* Listings = nullptr;
    if (!Data->TryGetArrayField(TEXT("villages"), Settlements)
        || !Data->TryGetArrayField(TEXT("homes"), Listings))
    {
        // The original four-capital export has no housing section.
        return !Settlements && !Listings;
    }

    for (const auto& Entry : *Settlements)
    {
        const auto Row = Entry->AsObject();
        FRealmVillage Village;
        double X, Y, Z;
        if (!Row.IsValid() || !Row->TryGetStringField(TEXT("name"), Village.Name)
            || !Row->TryGetNumberField(TEXT("realm"), Village.Realm)
            || Village.Realm < 0 || Village.Realm > 3
            || !Row->TryGetNumberField(TEXT("x"), X) || !Row->TryGetNumberField(TEXT("y"), Y)
            || !Row->TryGetNumberField(TEXT("z"), Z))
        {
            return false;
        }
        Row->TryGetStringField(TEXT("feature"), Village.Feature);
        Village.Center = ToUnreal(X, Y, Z);
        Villages.Add(MoveTemp(Village));
    }

    TSet<FString> Ids;
    for (const auto& Entry : *Listings)
    {
        const auto Row = Entry->AsObject();
        FRealmHome House;
        double X, Y, Z, DoorX, DoorY, VisitX, VisitY, Angle;
        if (!Row.IsValid() || !Row->TryGetStringField(TEXT("id"), House.Id)
            || House.Id.IsEmpty() || Ids.Contains(House.Id)
            || !Row->TryGetStringField(TEXT("name"), House.Name)
            || !Row->TryGetNumberField(TEXT("village"), House.Village)
            || !Villages.IsValidIndex(House.Village)
            || !Row->TryGetNumberField(TEXT("tier"), House.Tier)
            || House.Tier < 0 || House.Tier > 2
            || !Row->TryGetNumberField(TEXT("variant"), House.Variant)
            || House.Variant < 0 || House.Variant > 1
            || !Row->TryGetNumberField(TEXT("price"), House.Price)
            || House.Price <= 0 || House.Price > 1800
            || !Row->TryGetNumberField(TEXT("x"), X) || !Row->TryGetNumberField(TEXT("y"), Y)
            || !Row->TryGetNumberField(TEXT("z"), Z) || !Row->TryGetNumberField(TEXT("yaw"), Angle)
            || !Row->TryGetNumberField(TEXT("doorX"), DoorX) || !Row->TryGetNumberField(TEXT("doorY"), DoorY)
            || !Row->TryGetNumberField(TEXT("visitX"), VisitX) || !Row->TryGetNumberField(TEXT("visitY"), VisitY))
        {
            return false;
        }
        Ids.Add(House.Id);
        House.Center = ToUnreal(X, Y, Z);
        House.Door = ToUnreal(DoorX, DoorY, Z);
        House.Approach = ToUnreal(VisitX, VisitY, Z);
        House.Facing = FRotator(0, FMath::RadiansToDegrees(Angle), 0);
        Villages[House.Village].Homes.Add(Homes.Num());
        Homes.Add(MoveTemp(House));
    }
    for (const auto& Village : Villages)
    {
        if (Village.Homes.IsEmpty())
        {
            return false;
        }
    }
    return true;
}

bool ARealmWorld::ReadGeometry(const FString& Path, UMaterialInterface* Material)
{
    // Decode one little-endian section at a time to bound temporary memory.
    TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(*Path));
    if (!File || File->TotalSize() < 4)
    {
        return false;
    }
    uint32 Sections = 0;
    *File << Sections;
    if (Sections == 0 || Sections > 65536)
    {
        return false;
    }
    for (uint32 Section = 0; Section < Sections; ++Section)
    {
        uint32 Flags = 0, Count = 0, IndexCount = 0;
        *File << Flags << Count << IndexCount;
        const int64 Bytes = 16LL * Count + 4LL * IndexCount;
        if (File->IsError() || Count > 8000000 || IndexCount > 24000000
            || IndexCount % 3 != 0 || File->TotalSize() - File->Tell() < Bytes)
        {
            return false;
        }

        TArray<FRealmVertex> Input;
        TArray<int32> Faces;
        Input.SetNumUninitialized(Count);
        Faces.SetNumUninitialized(IndexCount);
        File->Serialize(Input.GetData(), 16LL * Count);
        File->Serialize(Faces.GetData(), 4LL * IndexCount);
        if (File->IsError())
        {
            return false;
        }
        if (Faces.IsEmpty())
        {
            continue;
        }

        TArray<FVector> Positions, Normals;
        TArray<FColor> Colors;
        Positions.Reserve(Count);
        Normals.Init(FVector::ZeroVector, Count);
        Colors.Reserve(Count);
        for (const FRealmVertex& P : Input)
        {
            Positions.Add(ToUnreal(P.X, P.Y, P.Z));
            Colors.Add(FLinearColor::FromSRGBColor(FColor(P.R, P.G, P.B, P.A)).ToFColor(false));
        }

        for (int32 I = 0; I < Faces.Num(); I += 3)
        {
            const int32 A = Faces[I], B = Faces[I+1], C = Faces[I+2];
            if (!Positions.IsValidIndex(A) || !Positions.IsValidIndex(B) || !Positions.IsValidIndex(C))
            {
                return false;
            }
            const FVector N = FVector::CrossProduct(Positions[B] - Positions[A], Positions[C] - Positions[A]);
            Normals[A] += N;
            Normals[B] += N;
            Normals[C] += N;
            // Unreal fronts are clockwise. Compute normals first from source CCW.
            Swap(Faces[I+1], Faces[I+2]);
        }
        for (FVector& N : Normals)
        {
            if (!N.Normalize())
            {
                N = FVector::UpVector;
            }
        }

        const bool bSolid = (Flags & 1u) != 0;
        const bool bWater = (Flags & 2u) != 0;
        UProceduralMeshComponent* Mesh = MakeLayer<UProceduralMeshComponent>(this, Generated);
        Mesh->SetMobility(EComponentMobility::Static);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->bUseAsyncCooking = false;
        Mesh->bUseComplexAsSimpleCollision = true;
        Mesh->SetCollisionObjectType(ECC_WorldStatic);
        Mesh->SetCollisionResponseToAllChannels(ECR_Block);
        Mesh->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(!bWater);
        Mesh->SetMaterial(0, Material);
        Mesh->CreateMeshSection(0, Positions, Faces, Normals, TArray<FVector2D>(), Colors,
            TArray<FProcMeshTangent>(), bSolid);
        Mesh->RegisterComponent();
    }
    return File->Tell() == File->TotalSize() && !Generated.IsEmpty();
}

void ARealmWorld::CreateDaylight()
{
    auto* Sky = MakeLayer<USkyAtmosphereComponent>(this, Generated);
    Sky->RegisterComponent();

    auto* Sun = MakeLayer<UDirectionalLightComponent>(this, Generated);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-35, -38, 0));
    Sun->SetAtmosphereSunLight(true);
    Sun->SetIntensity(5.0f);
    Sun->SetLightColor(FLinearColor(1.0f, 0.88f, 0.72f));
    Sun->SetDynamicShadowDistanceMovableLight(18000.0f);
    Sun->RegisterComponent();

    auto* Ambient = MakeLayer<USkyLightComponent>(this, Generated);
    Ambient->SetMobility(EComponentMobility::Movable);
    Ambient->SetIntensity(1.5f);
    Ambient->RegisterComponent();

    auto* Mist = MakeLayer<UExponentialHeightFogComponent>(this, Generated);
    Mist->SetFogDensity(0.014f);
    Mist->SetFogHeightFalloff(0.18f);
    Mist->SetStartDistance(3800.0f);
    Mist->SetFogInscatteringColor(FLinearColor(0.53f, 0.68f, 0.77f));
    Mist->RegisterComponent();
}

FVector ARealmWorld::Arrival(int32 Index) const
{
    if (!Places.IsValidIndex(Index))
    {
        return FVector(0, 0, 200.0);
    }
    FVector Point = Places[Index].Center + ToUnreal(0, 24, 0);
    // Start above the walking surface, even where the approach slopes.
    FHitResult Hit;
    const FVector Sweep(0, 0, 1200);
    if (GetWorld()->LineTraceSingleByObjectType(Hit, Point + Sweep, Point - Sweep, FCollisionObjectQueryParams(ECC_WorldStatic)))
    {
        Point.Z = Hit.ImpactPoint.Z;
    }
    return Point + FVector(0, 0, 114);
}

int32 ARealmWorld::NearestPlace(const FVector& Location) const
{
    int32 Best = INDEX_NONE;
    double Smallest = TNumericLimits<double>::Max();
    for (int32 I = 0; I < Places.Num(); ++I)
    {
        const double Dist = FVector::DistSquared2D(Places[I].Center, Location);
        if (Dist < Smallest)
        {
            Best = I;
            Smallest = Dist;
        }
    }
    return Best;
}
