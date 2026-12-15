#include "RealmRig.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "ProceduralMeshComponent.h"
#include "RealmGait.h"
#include "RealmGameMode.h"
#include "RealmStudio.h"

void ARealmExplorer::CreateBody()
{
    for (int32 J = 0; J < RealmRig::Count; ++J)
    {
        auto* Piece = CreateDefaultSubobject<UProceduralMeshComponent>(FName(RealmRig::Names[J]));
        const int32 Parent = RealmRig::Parent[J];
        if (Parent == INDEX_NONE)
        {
            Piece->SetupAttachment(GetCapsuleComponent());
        }
        else
        {
            Piece->SetupAttachment(Body[Parent].Get());
        }
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetGenerateOverlapEvents(false);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetCastShadow(true);
        Piece->bCastHiddenShadow = true;
        Body.Add(Piece);
    }
}

void ARealmExplorer::EquipHero()
{
    DrawLook(true);
    bBodyReady = Studio && Studio->bReady && Studio->Dress(Body, BodyScale);
    if (!bBodyReady)
    {
        UE_LOG(LogTemp, Error, TEXT("Cannot assemble the hero. Check Content/WorldData/Avatar."));
        return;
    }
    const double HalfHeight = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
    CameraArm->SetRelativeLocation(FVector(0, 0, 122.0 * BodyScale.Y - HalfHeight));
    CoatRest.Reset();
    if (const auto* Section = Body[RealmRig::Coat]->GetProcMeshSection(0))
    {
        for (const auto& Vertex : Section->ProcVertexBuffer)
        {
            CoatRest.Add(Vertex.Position);
        }
    }
    CoatPose.SetNumUninitialized(CoatRest.Num());
    bCoatMoving = false;
    AnimateBody(0);
}

void ARealmExplorer::AnimateBody(float DeltaSeconds)
{
    if (!bBodyReady)
    {
        return;
    }

    // Use actual travel speed so that running into a wall stops the stride.
    const float Speed = static_cast<float>(GetVelocity().Size2D());
    const float Motion = FMath::Clamp(Speed / 500.0f, 0.0f, 1.0f);
    const float Running = FMath::Clamp((Speed - 620.0f) / 630.0f, 0.0f, 1.0f);
    const float Falling = GetCharacterMovement()->IsFalling() ? 1.0f : 0.0f;
    MoveAmount = FMath::FInterpConstantTo(MoveAmount, Motion, DeltaSeconds, 8.0f);
    SprintAmount = FMath::FInterpConstantTo(SprintAmount, Running, DeltaSeconds, 5.0f);
    AirAmount = FMath::FInterpConstantTo(AirAmount, Falling, DeltaSeconds, 7.0f);
    const float Cadence = Motion * (1.72f + 0.51f * SprintAmount) / static_cast<float>(BodyScale.Y);
    constexpr float Cycle = 6.2831853f;
    StepPhase = FMath::Fmod(StepPhase + Cycle * DeltaSeconds * Cadence * (1.0f - AirAmount), Cycle);
    const FRealmGait Pose = FRealmGait::Sample(StepPhase, MoveAmount, SprintAmount, AirAmount);

    // Keep the lower boot on the walking surface as the legs swing. Only
    // the visible body moves here. Capsule, camera and collision stay steady.
    const double HipZ = 85.0 * BodyScale.Y - GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()
        - 2.0 - Pose.FootLift(BodyScale.Y, BodyScale.Z) * (1.0 - AirAmount);
    const double HipWidth = 8.6 * BodyScale.X;
    Body[RealmRig::Torso]->SetRelativeLocationAndRotation(FVector(0, 0, HipZ), FRotator(Pose.Lean, Pose.Twist, 0));
    Body[RealmRig::RightThigh]->SetRelativeLocationAndRotation(FVector(0, HipWidth, HipZ), FRotator(Pose.Right.Thigh, 0, 0));
    Body[RealmRig::LeftThigh]->SetRelativeLocationAndRotation(FVector(0, -HipWidth, HipZ), FRotator(Pose.Left.Thigh, 0, 0));
    Body[RealmRig::RightBoot]->SetRelativeRotation(FRotator(Pose.Right.Boot, 0, 0));
    Body[RealmRig::LeftBoot]->SetRelativeRotation(FRotator(Pose.Left.Boot, 0, 0));
    Body[RealmRig::RightArm]->SetRelativeRotation(FRotator(Pose.Right.Arm, 0, 0));
    Body[RealmRig::LeftArm]->SetRelativeRotation(FRotator(Pose.Left.Arm, 0, 0));
    Body[RealmRig::RightForearm]->SetRelativeRotation(FRotator(Pose.Right.Forearm, 0, 0));
    Body[RealmRig::LeftForearm]->SetRelativeRotation(FRotator(Pose.Left.Forearm, 0, 0));
    Body[RealmRig::Cloak]->SetRelativeRotation(FRotator(Pose.Cloak, 0, 0));

    // Flex only the coat skirt and its trim. The waist stays fixed under the
    // belt. Each side lifts over the advancing knee or the departing thigh.
    const bool bMoving = MoveAmount > 0 || AirAmount > 0;
    if ((bMoving || bCoatMoving) && !CoatRest.IsEmpty())
    {
        const double Right = FMath::Tan(FMath::DegreesToRadians(0.9 * (Pose.Right.Thigh - Pose.Lean)));
        const double Left = FMath::Tan(FMath::DegreesToRadians(0.9 * (Pose.Left.Thigh - Pose.Lean)));
        for (int32 I = 0; I < CoatRest.Num(); ++I)
        {
            const FVector P = CoatRest[I];
            const double Side = FMath::Clamp(0.5 + P.Y / (12.0 * BodyScale.X), 0.0, 1.0);
            const double Swing = FMath::Lerp(Left, Right, Side);
            const double Flare = FMath::Clamp(P.X / (10.0 * BodyScale.Z), -1.0, 1.0);
            const double Lift = FMath::Max(0.0, 6.0 * BodyScale.Y - P.Z) * FMath::Max(0.0, Swing * Flare);
            CoatPose[I] = P + FVector(Lift * Flare, 0, 0.32 * Lift);
        }
        Body[RealmRig::Coat]->UpdateMeshSection(0, CoatPose, {}, {}, {}, {});
        bCoatMoving = bMoving;
    }
}
