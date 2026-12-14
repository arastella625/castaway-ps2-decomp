#include "game/simulator/utility/Random.h"

extern "C" int rand(); // 0x47DC18

u32 GetSRandSeed()
{
    return srandSeed;
}

void SetSRandSeed(u32 seed)
{
    srandSeed = seed;
}

// The new seed is seed * 0x41C64E6D + 0x3039; the result is bits 16 to 47 of that product
// and sum taken in 64 bits, built from the 16-bit halves of the seed.
u32 GetNextRandomNumber()
{
    u32 seed = srandSeed;
    u32 low = seed & 0xFFFF;
    u32 high = seed >> 16;
    srandSeed = seed * 0x41C64E6D + 0x3039;
    return ((low * 0x4E6D + 0x3039) >> 16) + low * 0x41C6 + high * 0x4E6D + ((high * 0x41C6) << 16);
}

u32 RangedRandInt(u32 limit)
{
    return rand() % limit;
}
