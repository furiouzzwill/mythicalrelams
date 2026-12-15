#pragma once

// These are the three playable origins in the atlas. Hostile territory and
// the neutral shrine are travel destinations only.
struct FRealmIdentityRules
{
    static constexpr int OriginCount = 3;
    static constexpr int PortraitCount = 3;
    static constexpr int NameLimit = 20;
    static constexpr int FeatureCount = 10;

    static bool IncludePart(const int* Conditions, int Origin, const int* Choices)
    {
        if (Conditions[0] != -1 && Conditions[0] != Origin)
        {
            return false;
        }
        for (int I = 0; I < FeatureCount; ++I)
        {
            if (Conditions[I+1] != -1 && Conditions[I+1] != Choices[I])
            {
                return false;
            }
        }
        return true;
    }

    static constexpr int Cycle(int Value, int Step, int Count)
    {
        return Count > 0 ? ((Value + Step) % Count + Count) % Count : 0;
    }

    static constexpr bool IsChoice(int Origin, int Portrait)
    {
        return Origin >= 0 && Origin < OriginCount && Portrait >= 0 && Portrait < PortraitCount;
    }

    static constexpr int EyeHeightCm(int Origin)
    {
        return Origin == 1 ? 186 : (Origin == 2 ? 136 : 176);
    }

    static constexpr bool IsLetter(int C)
    {
        return (C >= 'A' && C <= 'Z') || (C >= 'a' && C <= 'z');
    }

    template<typename Character>
    static bool IsName(const Character* Value, int Length)
    {
        if (!Value || Length < 2 || Length > NameLimit)
        {
            return false;
        }
        bool PreviousLetter = false;
        for (int I = 0; I < Length; ++I)
        {
            const int C = Value[I];
            if (IsLetter(C))
            {
                PreviousLetter = true;
            }
            else if (PreviousLetter && (C == ' ' || C == '-' || C == 39))
            {
                PreviousLetter = false;
            }
            else
            {
                return false;
            }
        }
        return PreviousLetter;
    }
};
