#pragma once
#include "DisplayPolicy.h"

// Only internal pixel counts are previewed. Changing the output or monitor
// belongs exclusively to startup. All sizes below are physical pixels.
namespace ZeroDisplay::Scale7
{
    // H707Decision.json covers both directions for all menu/game pairs.
    // Release verification repeats the probes against the final payload.
    inline constexpr bool Measured2160 = true;
    inline constexpr int Heights[] = {900, 1080, 1440, 2160};
    inline constexpr int Cycle[] = {0, 1, 2, 3, 0};
    inline constexpr int Base[] = {2, 1, 2, 1, 2};
    inline constexpr int Full[] = {2, 3, 1, 3, 2};
    // Amendment A, section 6, followed by the return to 1080p.
    inline constexpr int OwnerSequence[] = {2, 3, 1, 2, 1};
    static_assert(sizeof(OwnerSequence)==sizeof(Cycle));

    constexpr int MaxChoice(FSize Size, bool Allow2160 = Measured2160)
    {
        return Size.Height >= 2160 && Allow2160 ? 3 : Size.Height >= 1440 ? 2 : Size.Height >= 1080 ? 1 : 0;
    }

    constexpr int Default(FSize Size)
    {
        return MaxChoice(Size, false);
    }

    constexpr int SavedChoice(FSize Size, int Height, bool Allow2160 = Measured2160)
    {
        for (int I = 1; I <= MaxChoice(Size, Allow2160); ++I)
            if (Height == Heights[I]) return I;
        return Default(Size);
    }

    constexpr int CycleChoice(int Current, int Direction, FSize Size, bool Allow2160 = Measured2160)
    {
        const int Last = MaxChoice(Size, Allow2160);
        if (!Last) return 0;
        if (Current < 1 || Current > Last) return Default(Size);
        return 1 + (Current - 1 + (Direction > 0 ? 1 : -1) + Last) % Last;
    }

    constexpr float Percent(int Choice, FSize Size)
    {
        return Choice < 0 || Choice > 3 || Size.Height <= Heights[Choice] ? 100.f
            // UE CVars serialize to four decimals. Round down before the
            // renderer rounds up to the next whole scene pixel.
            : float(1000000LL * Heights[Choice] / Size.Height) / 10000.f;
    }
}
