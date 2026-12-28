#ifndef GAME_EMEMORYMETERWIN_H
#define GAME_EMEMORYMETERWIN_H

#pragma interface

#include "common/types.h"
#include "game/GameData.h"

// Wii: Panelstateman, the base of the meter. On Wii it holds nothing but its vtable; PS2 has a word
// before that.
class Panelstateman {
public:
    int mState; // 0x00  Name ours.
    // vptr        0x04

    // Wii's types; no value of either is known.
    enum Panelstate { PANELSTATE_0 };
    enum PanelEvent { PANELEVENT_0 };

    Panelstateman() { mState = 0; }
    virtual ~Panelstateman() {} // 0x3514C8
    // Wii's names. Both are pure on PS2.
    virtual void SetState(Panelstate state) = 0;
    virtual void SetEvent(PanelEvent event, u32 value) = 0;
};

// Wii: EMemoryMeterWin, the object memory meter. GameData embeds it at +0x4. Each of the three
// kinds of memory it follows has a share of its budget and the amount itself. Field names ours.
class EMemoryMeterWin : public Panelstateman {
public:
    f32 mLevel;       // 0x08  how full the object memory is, 0 to 1
    f32 mRawLevel;    // 0x0c  the same before the limits
    f32 mModelShare;  // 0x10  of 1100
    int mModelKB;     // 0x14
    f32 mAnimShare;   // 0x18  of 300
    int mAnimKB;      // 0x1c
    f32 mOtherShare;  // 0x20  of 600
    int mOtherKB;     // 0x24
    int mObjectCount; // 0x28
    int mSkipPoll;    // 0x2c  Wii: SkipPollMemoryLevels

    EMemoryMeterWin();          // 0x34D5B8
    virtual ~EMemoryMeterWin(); // 0x34D618
    virtual void SetState(Panelstate state);             // 0x34D680
    virtual void SetEvent(PanelEvent event, u32 value);  // 0x3433A8
    void Init();             // 0x34D670  Wii's name
    void Reset();            // 0x34D678  Wii's name; empty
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
