#pragma once

// The four low bits are permanent capital rewards. Meridian and quest resets
// never add gold. One deed is always worth its full original price.
struct FRealmPurse
{
    static constexpr int StartingGold = 1000;
    static constexpr int SealValue = 200;
    int Gold = StartingGold;
    int RewardedSeals = 0;

    int Award(int Sigils)
    {
        const int Before = Gold;
        for (int Bit = 1; Bit <= 8; Bit <<= 1)
        {
            if ((Sigils & Bit) && !(RewardedSeals & Bit))
            {
                RewardedSeals |= Bit;
                Gold += SealValue;
            }
        }
        return Gold - Before;
    }

    int Quote(int Credit, int Price) const
    {
        return Gold + Credit - Price;
    }

    bool Exchange(int Credit, int Price)
    {
        if (Credit < 0 || Price < 0 || Quote(Credit, Price) < 0)
        {
            return false;
        }
        Gold = Quote(Credit, Price);
        return true;
    }
};
