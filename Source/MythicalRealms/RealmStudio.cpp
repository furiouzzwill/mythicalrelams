#include "RealmStudio.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "RealmRig.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    struct FRealmModelVertex
    {
        float X, Y, Z;
        float NX, NY, NZ;
        uint8 R, G, B, A;
    };
    static_assert(sizeof(FRealmModelVertex) == 28, "Avatar vertices must be 28 bytes");

    bool ReadSelections(const TArray<TSharedPtr<FJsonValue>>& Values, TArray<int32>& Out)
    {
        for (const auto& Value : Values)
        {
            double Number = 0;
            if (!Value->TryGetNumber(Number) || Number < -1 || Number > 255 || Number != int32(Number))
            {
                return false;
            }
            Out.Add(int32(Number));
        }
        return true;
    }
}

ARealmStudio::ARealmStudio()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Studio")));
    Avatar = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Avatar"));
    Surround = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Set"));
    for (UProceduralMeshComponent* Mesh : { Avatar.Get(), Surround.Get() })
    {
        Mesh->SetupAttachment(GetRootComponent());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
    }

    Lens = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("PortraitLens"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
    Lens->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    Lens->FOVAngle = 25;
    Lens->bCaptureEveryFrame = false;
    Lens->bCaptureOnMovement = false;
    Lens->MaxViewDistanceOverride = 1300;

    const auto Light = [this](const TCHAR* Name, FVector Location, FLinearColor Hue, float Intensity)
    {
        auto* Lamp = CreateDefaultSubobject<UPointLightComponent>(FName(Name));
        Lamp->SetupAttachment(GetRootComponent());
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetRelativeLocation(Location);
        Lamp->SetAttenuationRadius(650.0f);
        Lamp->SetLightColor(Hue);
        Lamp->SetIntensityUnits(ELightUnits::Candelas);
        Lamp->SetIntensity(Intensity);
        Lamp->SetCastShadows(false);
    };
    Light(TEXT("WarmKey"), FVector(-137, -114, 225), FLinearColor(1.0f, 0.82f, 0.66f), 8.0f);
    Light(TEXT("CoolFill"), FVector(-100, 143, 154), FLinearColor(0.57f, 0.76f, 1.0f), 4.5f);
    Light(TEXT("AmberRim"), FVector(105, 90, 195), FLinearColor(1.0f, 0.65f, 0.31f), 14.0f);
}

bool ARealmStudio::InitializeStudio()
{
    if (!LoadWardrobe())
    {
        UE_LOG(LogTemp, Error, TEXT("Check Content/WorldData/Avatar/parts.json and parts.bin"));
        Features.Reset();
        return false;
    }
    UMaterialInterface* Tint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/M_Realm.M_Realm"));
    if (Tint)
    {
        Avatar->SetMaterial(0, Tint);
        Surround->SetMaterial(0, Tint);
    }
    BuildSet();
    // A square target keeps the projection the same across viewport shapes.
    // The HUD crops a central vertical strip from this capture.
    Picture = NewObject<UTextureRenderTarget2D>(this);
    Picture->RenderTargetFormat = RTF_RGBA8;
    Picture->ClearColor = FLinearColor(0.01f, 0.017f, 0.023f, 1);
    Picture->InitAutoFormat(1024, 1024);
    Picture->UpdateResourceImmediate(true);
    Lens->TextureTarget = Picture;
    Lens->ShowOnlyComponent(Avatar.Get());
    Lens->ShowOnlyComponent(Surround.Get());
    Lens->ShowFlags.SetFog(false);
    Lens->ShowFlags.SetAtmosphere(false);
    Lens->ShowFlags.SetMotionBlur(false);
    Lens->ShowFlags.SetEyeAdaptation(false);
    bReady = true;
    return true;
}

bool ARealmStudio::LoadWardrobe()
{
    const FString Dir = FPaths::ProjectContentDir() / TEXT("WorldData/Avatar");
    FString Raw;
    if (!FFileHelper::LoadFileToString(Raw, *(Dir / TEXT("parts.json")))
        || !FFileHelper::LoadFileToArray(Packed, *(Dir / TEXT("parts.bin"))))
    {
        return false;
    }
    const auto Reader = TJsonReaderFactory<>::Create(Raw);
    TSharedPtr<FJsonObject> Data;
    const TArray<TSharedPtr<FJsonValue>> *Rows = nullptr, *Looks = nullptr, *Bodies = nullptr, *Items = nullptr;
    if (!FJsonSerializer::Deserialize(Reader, Data) || !Data.IsValid()
        || !Data->TryGetArrayField(TEXT("features"), Rows) || Rows->Num() != FRealmIdentityRules::FeatureCount
        || !Data->TryGetArrayField(TEXT("presets"), Looks) || Looks->Num() != 9
        || !Data->TryGetArrayField(TEXT("scales"), Bodies) || Bodies->Num() != 3
        || !Data->TryGetArrayField(TEXT("parts"), Items) || Items->IsEmpty())
    {
        return false;
    }
    for (const auto& Row : *Rows)
    {
        const auto Feature = Row->AsObject();
        FRealmStyleChoice& Choice = Features.AddDefaulted_GetRef();
        const TArray<TSharedPtr<FJsonValue>> *Options = nullptr, *Colors = nullptr;
        if (!Feature.IsValid() || !Feature->TryGetStringField(TEXT("label"), Choice.Label)
            || !Feature->TryGetArrayField(TEXT("options"), Options) || Options->IsEmpty()
            || !Feature->TryGetArrayField(TEXT("colors"), Colors)
            || (!Colors->IsEmpty() && Colors->Num() != Options->Num()))
        {
            return false;
        }
        for (const auto& Value : *Options)
        {
            Choice.Names.Add(Value->AsString());
        }
        for (const auto& Color : *Colors)
        {
            Choice.Colors.Add(FLinearColor::FromSRGBColor(FColor::FromHex(Color->AsString())));
        }
    }
    for (const auto& Look : *Looks)
    {
        TArray<int32>& Values = Presets.AddDefaulted_GetRef();
        if (!ReadSelections(Look->AsArray(), Values) || !IsOutfit(Values))
        {
            return false;
        }
    }
    for (const auto& Scale : *Bodies)
    {
        const auto& XYZ = Scale->AsArray();
        if (XYZ.Num() != 3)
        {
            return false;
        }
        const FVector Size(XYZ[0]->AsNumber(), XYZ[1]->AsNumber(), XYZ[2]->AsNumber());
        if (Size.ContainsNaN() || Size.GetMin() <= 0 || Size.GetMax() > 3)
        {
            return false;
        }
        Scales.Add(Size);
    }
    for (const auto& Item : *Items)
    {
        const auto Row = Item->AsObject();
        FRealmPart& Part = Parts.AddDefaulted_GetRef();
        const TArray<TSharedPtr<FJsonValue>>* Rules = nullptr;
        if (!Row.IsValid() || !Row->TryGetNumberField(TEXT("offset"), Part.Offset)
            || !Row->TryGetNumberField(TEXT("count"), Part.Vertices)
            || !Row->TryGetNumberField(TEXT("indices"), Part.Indices)
            || !Row->TryGetNumberField(TEXT("tint"), Part.Tint)
            || !Row->TryGetArrayField(TEXT("when"), Rules) || Rules->Num() != Features.Num() + 1
            || !ReadSelections(*Rules, Part.When) || Part.Offset < 0 || Part.Vertices <= 0
            || Part.Indices <= 0 || Part.Indices % 3 != 0
            || Part.Offset + 28LL*Part.Vertices + 4LL*Part.Indices > Packed.Num()
            || (Part.Tint != INDEX_NONE && (!Features.IsValidIndex(Part.Tint)
                || Features[Part.Tint].Colors.IsEmpty())))
        {
            return false;
        }
        // Half-open vertex ranges in the original garment. Unassigned vertices
        // stay with the torso, including the hair, head and all accessories.
        const TSharedPtr<FJsonObject>* Rig = nullptr;
        if (Row->TryGetObjectField(TEXT("rig"), Rig))
        {
            for (int32 Joint = 1; Joint < RealmRig::Count; ++Joint)
            {
                const TArray<TSharedPtr<FJsonValue>>* Range = nullptr;
                if ((*Rig)->TryGetArrayField(RealmRig::Names[Joint], Range))
                {
                    int32 First, End;
                    if (Range->Num() != 2 || !(*Range)[0]->TryGetNumber(First)
                        || !(*Range)[1]->TryGetNumber(End) || First < 0 || First >= End || End > Part.Vertices)
                    {
                        return false;
                    }
                    Part.Rig.Add(FRealmPart::FSpan{Joint, First, End});
                }
            }
        }
    }
    return true;
}

bool ARealmStudio::IsOutfit(const TArray<int32>& Choices) const
{
    if (Choices.Num() != FRealmIdentityRules::FeatureCount || Choices.Num() != Features.Num())
    {
        return false;
    }
    for (int32 I = 0; I < Choices.Num(); ++I)
    {
        if (!Features[I].Names.IsValidIndex(Choices[I]))
        {
            return false;
        }
    }
    return true;
}

void ARealmStudio::Resolve(int32 Origin, int32 Preset, TArray<int32>& Choices) const
{
    if (bReady && FRealmIdentityRules::IsChoice(Origin, Preset) && !IsOutfit(Choices))
    {
        Choices = Presets[Origin * FRealmIdentityRules::PortraitCount + Preset];
    }
}

void ARealmStudio::ApplyLook(int32 Origin, const TArray<int32>& Choices)
{
    if (!bReady || !Scales.IsValidIndex(Origin) || !IsOutfit(Choices)
        || (CurrentOrigin == Origin && CurrentChoices == Choices))
    {
        return;
    }
    TArray<FVector> Points, Normals;
    TArray<int32> Faces;
    TArray<FColor> Colors;
    TArray<FProcMeshTangent> Tangents;
    const FVector Size = Scales[Origin];
    for (const auto& Part : Parts)
    {
        if (!FRealmIdentityRules::IncludePart(Part.When.GetData(), Origin, Choices.GetData()))
        {
            continue;
        }
        const int32 Base = Points.Num();
        const FLinearColor Tint = Part.Tint == INDEX_NONE ? FLinearColor::White
            : Features[Part.Tint].Colors[Choices[Part.Tint]];
        const uint8* Cursor = Packed.GetData() + Part.Offset;
        for (int32 I = 0; I < Part.Vertices; ++I)
        {
            FRealmModelVertex V;
            FMemory::Memcpy(&V, Cursor, sizeof(V));
            Cursor += sizeof(V);
            // Source +Z points at the camera. Mapping it to Unreal -X keeps
            // +X on screen right and flips CCW fronts to Unreal clockwise.
            Points.Emplace(-V.Z*Size.Z, V.X*Size.X, V.Y*Size.Y);
            FVector N(-V.NZ/Size.Z, V.NX/Size.X, V.NY/Size.Y);
            N.Normalize();
            Normals.Add(N);
            FVector Tangent, Binormal;
            N.FindBestAxisVectors(Tangent, Binormal);
            Tangents.Emplace(Tangent, false);
            const FLinearColor Diffuse = FLinearColor::FromSRGBColor(FColor(V.R, V.G, V.B, V.A));
            Colors.Add((Diffuse * Tint).ToFColor(false));
        }
        for (int32 I = 0; I < Part.Indices; ++I)
        {
            int32 Local;
            FMemory::Memcpy(&Local, Cursor, sizeof(Local));
            Cursor += sizeof(Local);
            if (Local < 0 || Local >= Part.Vertices)
            {
                UE_LOG(LogTemp, Error, TEXT("Invalid avatar index in part at byte %d"), Part.Offset);
                return;
            }
            Faces.Add(Base + Local);
        }
    }
    if (!Faces.IsEmpty())
    {
        Avatar->CreateMeshSection(0, Points, Faces, Normals, TArray<FVector2D>(), Colors, Tangents, false);
        CurrentOrigin = Origin;
        CurrentChoices = Choices;
        MoveCamera();
        CaptureFrames = 3;
    }
}

bool ARealmStudio::Dress(const TArray<TObjectPtr<UProceduralMeshComponent>>& Body, FVector& OutScale) const
{
    // Only called after loading or accepting a character. Reuse the resolved
    // portrait geometry and dyes without coupling gameplay to the preview yaw.
    const FProcMeshSection* Source = Avatar->GetProcMeshSection(0);
    if (!Source || Body.Num() != RealmRig::Count || !Scales.IsValidIndex(CurrentOrigin))
    {
        return false;
    }
    const FVector Size = Scales[CurrentOrigin];
    TArray<int32> JointForVertex;
    for (const FRealmPart& Part : Parts)
    {
        if (FRealmIdentityRules::IncludePart(Part.When.GetData(), CurrentOrigin, CurrentChoices.GetData()))
        {
            const int32 Base = JointForVertex.AddZeroed(Part.Vertices);
            for (const auto& Span : Part.Rig)
            {
                for (int32 I = Span.First; I < Span.End; ++I)
                {
                    JointForVertex[Base + I] = Span.Joint;
                }
            }
        }
    }
    if (JointForVertex.Num() != Source->ProcVertexBuffer.Num())
    {
        return false;
    }

    FVector Pivots[RealmRig::Count];
    FProcMeshSection Sections[RealmRig::Count];
    for (int32 J = 0; J < RealmRig::Count; ++J)
    {
        Pivots[J] = RealmRig::Pivot(J, Size, CurrentChoices[0] == 1);
    }
    TArray<int32> Local;
    Local.Reserve(JointForVertex.Num());
    const FVector Turn(-1, -1, 1); // The portrait faces -X. Rotate 180 degrees about Z.
    for (int32 I = 0; I < JointForVertex.Num(); ++I)
    {
        const int32 J = JointForVertex[I];
        auto& Section = Sections[J];
        auto V = Source->ProcVertexBuffer[I];
        V.Position = V.Position * Turn - Pivots[J];
        V.Normal *= Turn;
        V.Tangent.TangentX *= Turn;
        Section.SectionLocalBox += V.Position;
        Local.Add(Section.ProcVertexBuffer.Add(V));
    }
    const auto& Faces = Source->ProcIndexBuffer;
    for (int32 I = 0; I < Faces.Num(); I += 3)
    {
        const int32 J = JointForVertex[Faces[I]];
        if (JointForVertex[Faces[I+1]] != J || JointForVertex[Faces[I+2]] != J)
        {
            UE_LOG(LogTemp, Error, TEXT("Avatar rig splits a triangle across joints"));
            return false;
        }
        for (int32 K = 0; K < 3; ++K)
        {
            Sections[J].ProcIndexBuffer.Add(Local[Faces[I+K]]);
        }
    }
    for (int32 J = 0; J < RealmRig::Count; ++J)
    {
        const int32 Parent = RealmRig::Parent[J];
        if (Parent != INDEX_NONE)
        {
            Body[J]->SetRelativeLocation(Pivots[J] - Pivots[Parent]);
        }
        Body[J]->SetMaterial(0, Avatar->GetMaterial(0));
        Body[J]->SetProcMeshSection(0, Sections[J]);
    }
    OutScale = Size;
    return true;
}

void ARealmStudio::BuildSet()
{
    // Seamless charcoal backdrop and floor. The model casts real shadows.
    TArray<FVector> Points {
        { -400, -480, -1 }, { -400, 480, -1 }, { 180, 480, -1 }, { 180, -480, -1 },
        { 180, -480, -1 }, { 180, 480, -1 }, { 180, 480, 135 }, { 180, -480, 135 },
        { 180, -480, 390 }, { 180, 480, 390 }
    };
    TArray<int32> Faces { 0,1,2, 2,3,0, 4,5,6, 6,7,4, 7,6,9, 9,8,7 };
    TArray<FVector> Normals;
    TArray<FColor> Colors;
    for (int32 I = 0; I < Points.Num(); ++I)
    {
        Normals.Add(I < 4 ? FVector::UpVector : FVector(-1,0,0));
        Colors.Add(I < 4 ? FColor(8,12,15) : (I == 6 || I == 7 ? FColor(14,21,26) : FColor(3,5,6)));
    }
    Surround->SetCastShadow(false);
    Surround->CreateMeshSection(0, Points, Faces, Normals, TArray<FVector2D>(), Colors, TArray<FProcMeshTangent>(), false);
}

void ARealmStudio::SetView(bool bCloseUp, float Yaw, bool bSnap)
{
    TargetYaw = Yaw;
    TargetHeadWeight = bCloseUp ? 1.0f : 0.0f;
    if (bSnap)
    {
        CurrentYaw = TargetYaw;
        HeadWeight = TargetHeadWeight;
        MoveCamera();
    }
    CaptureFrames = 3;
}

void ARealmStudio::MoveCamera()
{
    if (!Scales.IsValidIndex(CurrentOrigin))
    {
        return;
    }
    const FVector Scale = Scales[CurrentOrigin];
    const double Centre = FMath::Lerp(87.0 * Scale.Y, 156.0 * Scale.Y, double(HeadWeight));
    const double Span = FMath::Lerp(198.0 * Scale.Y, 44.0 * FMath::Max(Scale.X, Scale.Y), double(HeadWeight));
    const double Distance = 0.5 * Span / FMath::Tan(FMath::DegreesToRadians(12.5)) + HeadWeight * 8.0;
    Lens->SetRelativeLocation(FVector(-Distance, 0, Centre));
    Avatar->SetRelativeRotation(FRotator(0, CurrentYaw, 0));
}

void ARealmStudio::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (CurrentOrigin == INDEX_NONE)
    {
        return;
    }
    if (CurrentYaw != TargetYaw || HeadWeight != TargetHeadWeight)
    {
        CurrentYaw = FMath::FInterpConstantTo(CurrentYaw, TargetYaw, DeltaSeconds, 180.0f);
        HeadWeight = FMath::FInterpConstantTo(HeadWeight, TargetHeadWeight, DeltaSeconds, 4.0f);
        MoveCamera();
        CaptureFrames = 2;
    }
    if (CaptureFrames > 0)
    {
        Lens->CaptureScene();
        --CaptureFrames;
    }
}
