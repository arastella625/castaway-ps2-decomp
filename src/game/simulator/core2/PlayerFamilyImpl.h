#ifndef GAME_SIMULATOR_CORE2_PLAYERFAMILYIMPL_H
#define GAME_SIMULATOR_CORE2_PLAYERFAMILYIMPL_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core2/FamilyImpl.h"

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
// It derives from FamilyImpl: ClearFamily and DoStream call FamilyImpl's first.
class PlayerFamilyImpl : public FamilyImpl {
public:
    s16 mStats[25]; // 0x5c  cleared by ClearFamily, streamed as 25 shorts

    PlayerFamilyImpl(int number);        // 0x1DE438
    PlayerFamilyImpl(FamilyImpl *other); // 0x1DE470
    bool ShouldSerializeMotives();
    int GetResfileStorageId(s16 id);
    int GetStatValue(int index) const;
    int SetStatValue(int index, s16 value);
    int GetStatRef(int index, const s16 **ref);
    void ClearFamily();
    void DoStream(ReconBuffer *buffer, int a);
    // Empty: it stores its own vtable (0x4B6FA0), then FamilyImpl's destructor runs.
    ~PlayerFamilyImpl();
};

#endif
