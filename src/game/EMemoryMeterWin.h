#ifndef GAME_EMEMORYMETERWIN_H
#define GAME_EMEMORYMETERWIN_H

#include "common/types.h"
#include "game/GameData.h"

// Wii: EMemoryMeterWin, the object memory meter. GameData embeds it at +0x4.
class EMemoryMeterWin {
public:
    u32 pad_0x0[2];
    f32 mLevel; // 0x08  how full the object memory is, 0 to 1. Name ours.
    u32 pad_0xc[8];
    int mSkipPoll; // 0x2c  Wii: SkipPollMemoryLevels. Name ours.

    void Init();             // 0x34D670  Wii's name
    void PollMemoryLevels(); // 0x339300
    // Wii's name, inlined on PS2 (HUTIO::DeleteHutPlacementObject).
    void SkipPollMemoryLevels(bool skip) { mSkipPoll = skip; }
    // Wii's name: whether things that cost this much would still fit. The crafting screen asks
    // with a hut's numbers before placing it.
    bool TestPlacementCostOK(int a, int b, int c); // 0x34D6A0
};

// Wii: GameData::GetMemoryMeterWin, inlined on PS2. Takes the GameData so GameData.h needs no
// edit.
inline EMemoryMeterWin *GetMemoryMeterWin(GameData *data)
{
    return (EMemoryMeterWin *)data->pad_0x4;
}

#endif
