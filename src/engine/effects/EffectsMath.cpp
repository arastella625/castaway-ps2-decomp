#include "engine/effects/EffectsManager.h"

namespace Effects {

// The next number: the sum of two of the last twenty.
static inline u32 NextRand2()
{
    int index = gRandIndexk2 - 1;
    int other = index + 3;
    if (index < 0)
        index = 19;
    else if (other > 19)
        other -= 20;
    u32 value = gRandTable2[index] + gRandTable2[other];
    gRandTable2[index] = value;
    gRandIndexk2 = index;
    return value;
}

void PreComputeRand32Table()
{
    for (int i = 0; i < 128; i++)
        gPrecomputedRand32Table[i] = NextRand2();
    gPrecomputedTableIndex = 0;
}

// Park and Miller's generator, 16807 * seed modulo 2^31 - 1, without a division.
void SetSeed2(int seed)
{
    gRandIndexk2 = 20;
    gRand = seed;
    for (int i = 0; i < 20; i++) {
        u32 high = ((u32)gRand >> 16) * 16807;
        u32 low = ((u32)gRand & 0xFFFF) * 16807;
        gRand = low + ((high & 0x7FFF) << 16) + (high >> 15);
        if (gRand < 0)
            gRand += 0x80000001;
        gRandTable2[i] = gRand;
    }
}

void InitEffectsMath()
{
}

void InitUnusedNumbers()
{
    gUnusedNumber1 = 0x49;
    gUnusedNumber2 = 0x125;
}

} // namespace Effects
