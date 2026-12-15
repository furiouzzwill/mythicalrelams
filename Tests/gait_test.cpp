// Build and run from the project root with a C++17 compiler, no UE SDK needed.
// c++ -std=c++17 Tests/gait_test.cpp -o /tmp/gait_test && /tmp/gait_test
#include "../Source/MythicalRealms/RealmGait.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
    constexpr float Pi = 3.14159265f;
    const auto Idle = FRealmGait::Sample(0, 0, 0, 0);
    assert(Idle.Left.Thigh == 0 && Idle.Right.Arm == 0 && Idle.FootLift(1, 1) == 0);
    const auto Run = FRealmGait::Sample(Pi/2, 1, 1, 0);
    assert(Run.Right.Thigh > 0 && Run.Right.Arm < 0 && Run.Left.Thigh < 0 && Run.Left.Arm > 0);
    assert(Run.Lean < 0 && Run.Cloak < Run.Lean);
    const auto Jump = FRealmGait::Sample(0, 0, 0, 1);
    const double Sizes[][2] = {{1, 1}, {1.052, .98}, {.824, 1.1}};
    for (int I = 0; I < 360; ++I)
    {
        const float Phase = I * Pi / 180;
        const auto Air = FRealmGait::Sample(Phase, 1, 1, 1);
        assert(Air.Left.Thigh == Jump.Left.Thigh && Air.Right.Arm == Jump.Right.Arm);
        for (int J = 0; J <= 10; ++J)
        {
            const float Sprint = J / 10.0f;
            const auto A = FRealmGait::Sample(Phase, 1, Sprint, 0);
            const auto B = FRealmGait::Sample(Phase + Pi, 1, Sprint, 0);
            assert(std::abs(A.Left.Thigh - B.Right.Thigh) < .001f);
            assert(std::abs(A.Left.Boot - B.Right.Boot) < .001f);
            assert(std::abs(A.Left.Arm - B.Right.Arm) < .001f);
            assert(std::abs(A.Left.Forearm - B.Right.Forearm) < .001f);
            assert(A.Right.Boot <= 0 && A.Right.Forearm >= 0);
            for (const auto& Size : Sizes)
            {
                const double Lift = A.FootLift(Size[0], Size[1]);
                assert(std::isfinite(Lift) && std::abs(Lift) < 10);
            }
        }
    }
    std::puts("Idle, alternating strides, sprint, boot clearance and jump poses passed.");
}
