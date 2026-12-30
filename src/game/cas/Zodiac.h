#ifndef GAME_CAS_ZODIAC_H
#define GAME_CAS_ZODIAC_H

#include "common/types.h"

// The star signs, 1 (Aries) to 12 (Pisces). Wii's names.
bool InitZodiac();                             // 0x131858
s16 ComputeZodiacSign(const s16 *personality); // 0x1319A8
const u16 *GetZodiacName(s16 sign);            // 0x1456E8

// The same from the five values the personality screen keeps.
s16 ComputeZodiacSignFromSimDesc(const u8 *values); // 0x1455C0

#endif
