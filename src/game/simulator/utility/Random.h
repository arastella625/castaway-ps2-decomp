#ifndef GAME_SIMULATOR_UTILITY_RANDOM_H
#define GAME_SIMULATOR_UTILITY_RANDOM_H

#include "common/types.h"

// Wii utility: the simulator's own random numbers, a linear congruential generator over
// srandSeed (multiplier 0x41C64E6D, increment 0x3039, the C library's constants).
extern u32 srandSeed; // 0x5112E8

u32 GetSRandSeed();          // 0x262AD0
void SetSRandSeed(u32 seed); // 0x262AE0
u32 GetNextRandomNumber();   // 0x262AF0
// rand() modulo the limit, unsigned.
u32 RangedRandInt(u32 limit); // 0x262B48

#endif
