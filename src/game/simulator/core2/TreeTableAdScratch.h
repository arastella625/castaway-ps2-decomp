#ifndef GAME_SIMULATOR_CORE2_TREETABLEADSCRATCH_H
#define GAME_SIMULATOR_CORE2_TREETABLEADSCRATCH_H

#include "common/types.h"

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class TreeTableAdScratch {
public:
    u8 pad_0x0[0x4];
    s16 field_0x4; // 0x04
    s16 field_0x6; // 0x06
    s16 field_0x8; // 0x08
    u8 pad_0xa[0x2];
    s32 field_0xc; // 0x0c

    s16 GetPersonalityAd() const;
    void SetPersonalityAd(int value);
    s16 GetMin() const;
    void SetMin(int value);
    // The maximum is not stored: it is min + range, and SetMax stores the range.
    int GetMax() const;
    void SetMax(int value);
    s16 GetRange() const;
    void SetRange(int value);
    void AddRef();
};

#endif
