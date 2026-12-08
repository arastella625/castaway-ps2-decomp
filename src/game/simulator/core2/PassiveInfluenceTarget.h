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

    cXObject *GetObject();
    int GetType();
    PassiveInfluenceTileVector *GetTileVector();
    ~PassiveInfluenceTarget(); // not matched yet: the swap of its vectors
};

#endif
