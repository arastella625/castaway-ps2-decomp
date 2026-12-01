#ifndef GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEMOVABLE_H
#define GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEMOVABLE_H

#include "common/types.h"
#include "game/simulator/core2/PassiveInfluenceTileVector.h"

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class PassiveInfluenceMovable {
public:
    u8 pad_0x0[0x4];
    u32 field_0x4; // 0x04

    // Wii: m_TileVector, one 16-byte vector shared by the class (Wii 0x8048E0B8 and on).
    static PassiveInfluenceTileVector m_TileVector;

    u32 GetObject();
    int GetType();
    PassiveInfluenceTileVector *GetTileVector();
};

#endif
