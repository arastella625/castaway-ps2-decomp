#ifndef GAME_ANIMATION_EFFECTS_H
#define GAME_ANIMATION_EFFECTS_H

#include "common/types.h"

// Wii: Effects (game/animation), a table of precomputed random numbers read in turn. Wii
// keeps Rand2 and Rand2f as functions; PS2 inlines them (WeatherManager::GetDamageEvents).
class Effects {
public:
    static const int kPreComputedTableSize;  // 0x4FF984, a power of two
    static u32 gPrecomputedTableIndex;       // 0x49FE18
    static u32 gPrecomputedRand32Table[];    // 0x57B300

    static u32 Rand2()
    {
        u32 index = gPrecomputedTableIndex & (kPreComputedTableSize - 1);
        gPrecomputedTableIndex = index + 1;
        return gPrecomputedRand32Table[index];
    }
    // 0 to 1: the random bits as a float's mantissa between 1 and 2, less 1. The game masks
    // with sll 9, srl 9 and subtracts 1.0 from the same 0x3F800000 it ORs in.
    static f32 Rand2f()
    {
        FloatBits one;
        one.i = 0x3F800000;
        FloatBits value;
        value.i = ((Rand2() << 9) >> 9) | one.i;
        return value.f - one.f;
    }

    union FloatBits {
        f32 f;
        u32 i;
    };
};

#endif
