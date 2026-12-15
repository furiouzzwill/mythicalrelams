#pragma once

#include <cmath>

// Local pitch in degrees. Positive pitch swings a downward limb forward.
// Phase advances once per pair of steps. The two sides are half a cycle apart.
struct FRealmGait
{
    struct FSide
    {
        float Thigh, Boot, Arm, Forearm;
    };

    FSide Right, Left;
    float Lean, Twist, Cloak;

    double FootLift(double Height, double Depth) const
    {
        // Height of the lower heel or toe relative to the standing pose.
        const auto Sole = [=](const FSide& Side, double Offset)
        {
            constexpr double Radians = 0.017453292519943295;
            const double Hip = Side.Thigh * Radians;
            const double Knee = (Side.Thigh + Side.Boot) * Radians;
            const double Edge = Knee < 0 ? 18.9 : -7.5;
            return Height * (47*(1-std::cos(Hip)) + 38*(1-std::cos(Knee)))
                + Depth * (Offset*std::sin(Hip) + Edge*std::sin(Knee));
        };
        const double A = Sole(Right, -2.8);
        const double B = Sole(Left, 2.8);
        return A < B ? A : B;
    }

    static FRealmGait Sample(float Phase, float Moving, float Sprint, float Air)
    {
        const float Swing = std::sin(Phase);
        const float Recovery = std::cos(Phase);
        const float Ground = Moving * (1.0f - Air);
        const auto Side = [=](float Sign) -> FSide
        {
            const float Forward = Sign * Swing;
            const float Lift = Sign * Recovery > 0 ? Sign * Recovery : 0.0f;
            const float Flex = Lift * Lift;
            return {
                Ground * ((24 + 11*Sprint)*Forward + (12 + 9*Sprint)*Flex) + Air*(13 + 16*Sign),
                -Ground * ((32 + 19*Sprint)*Flex + 3) - Air*(29 + 10*Sign),
                -Ground * ((21 + 12*Sprint)*Forward + 7) - Air*(12 + 18*Sign),
                Ground * (19 + 23*Sprint - 6*Forward) + 26*Air
            };
        };
        return {Side(1), Side(-1), -Ground*(4 + 4*Sprint) - 4*Air,
            4*Swing*Ground, -Ground*(11 + 9*Sprint + 2*Recovery) - 17*Air};
    }
};
