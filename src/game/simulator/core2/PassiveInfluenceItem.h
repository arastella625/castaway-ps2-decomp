#ifndef GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEITEM_H
#define GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEITEM_H

// The vtable stays an external symbol, so the rebuild links the game's copy at 0x4B8930.
#pragma interface

#include "common/types.h"
#include "game/simulator/core2/PassiveInfluenceTileVector.h"

class cXObject;

// Wii: PassiveInfluenceItem, what the passive influence system keeps for an object that
// advertises to Sims nearby. Its vtable (0x4B8930) has three __pure_virtual slots, then the
// destructor; the slot names are the Wii's. The vptr is its only member.
class PassiveInfluenceItem {
public:
    virtual cXObject *GetObject() = 0;
    virtual int GetType() = 0; // 1 object, 2 target, 3 movable, 4 portal
    virtual PassiveInfluenceTileVector *GetTileVector() = 0;
    // Inline: the subclasses' destructors end with this vtable's store.
    virtual ~PassiveInfluenceItem() {}
};

#endif
