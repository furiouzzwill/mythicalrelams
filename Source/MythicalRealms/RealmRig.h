#pragma once

#include "CoreMinimal.h"

// Each rigid piece pivots inside overlapping cloth, a boot cuff or a bracer.
// The order is parent first. The two thighs and the torso attach to the capsule.
namespace RealmRig
{
    enum EJoint
    {
        Torso, RightThigh, RightBoot, LeftThigh, LeftBoot,
        RightArm, RightForearm, LeftArm, LeftForearm, Cloak, Coat, Count
    };

    inline constexpr const TCHAR* Names[Count] = {
        TEXT("Torso"), TEXT("RightThigh"), TEXT("RightBoot"), TEXT("LeftThigh"), TEXT("LeftBoot"),
        TEXT("RightArm"), TEXT("RightForearm"), TEXT("LeftArm"), TEXT("LeftForearm"), TEXT("Cloak"), TEXT("Coat")
    };

    inline constexpr int32 Parent[Count] = {
        INDEX_NONE, INDEX_NONE, RightThigh, INDEX_NONE, LeftThigh,
        Torso, RightArm, Torso, LeftArm, Torso, Torso
    };

    // Mesh data uses X across, Y up, Z forward. Convert to the pawn's +X forward.
    inline FVector Pivot(int32 Joint, const FVector& Size, bool bSlim)
    {
        const double Shoulder = bSlim ? 17.7 : 20.0;
        const FVector Pivots[Count] = {
            {0, 0, 85}, {0, 8.6, 85}, {-2.8, 12, 38}, {0, -8.6, 85}, {2.8, -12, 38},
            {0, Shoulder, 133}, {2.5, Shoulder+6, 96}, {0, -Shoulder, 133}, {2.5, -Shoulder-6, 96},
            {-14, 0, 134}, {0, 0, 85}
        };
        return Pivots[Joint] * FVector(Size.Z, Size.X, Size.Y);
    }
}
