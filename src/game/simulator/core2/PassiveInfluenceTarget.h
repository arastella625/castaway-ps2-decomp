#ifndef GAME_SIMULATOR_CORE2_PASSIVEINFLUENCETARGET_H
#define GAME_SIMULATOR_CORE2_PASSIVEINFLUENCETARGET_H

// The vtable stays an external symbol, so the rebuild links the game's copy at 0x4B7410.
#pragma interface

#include "common/types.h"
#include "game/simulator/core2/PassiveInfluenceItem.h"
#include "game/simulator/core2/PassiveInfluenceTileVector.h"

// Wii: PassiveInfluenceTarget: an influence with its own tiles at +8; its destructor (0x1DB008)
// also clears a list of (cXObject *, int) pairs.
class PassiveInfluenceTarget : public PassiveInfluenceItem {
public:
    cXObject *mObject; // 0x04
    PassiveInfluenceTileVector mTileVector; // 0x08  Wii: GetTileVector
    s8 field_0x18;                          // 0x18  matched with PassiveInfluenceObject's 0x1b
    u8 pad_0x19[0x3];
    // What ApplyInfluence did to it: the object, and how long (its temp 0, 30 when that is 0).
    eastl::list<eastl::pair<cXObject *, int>, eastl::allocator> mApplied; // 0x1c  name ours

    PassiveInfluenceTarget() : mApplied(eastl::allocator()) {}

    cXObject *GetObject();
    int GetType();
    PassiveInfluenceTileVector *GetTileVector();
    ~PassiveInfluenceTarget(); // 0x1DB008
};

#endif
