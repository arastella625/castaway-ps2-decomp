#ifndef GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEPORTAL_H
#define GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEPORTAL_H

// The vtable stays an external symbol, so the rebuild links the game's copy at 0x4B73E0.
#pragma interface

#include "common/types.h"
#include "game/simulator/core2/PassiveInfluenceItem.h"
#include "game/simulator/core2/PassiveInfluenceTileVector.h"

// Wii: PassiveInfluencePortal: a portal's influence. Its tiles are the class's shared m_TileVector;
// its destructor (0x1DB1A0) also clears a list of (cXObject *, int) pairs.
class PassiveInfluencePortal : public PassiveInfluenceItem {
public:
    cXObject *mObject; // 0x04
    // What ApplyInfluence did to it: the object, and how long (its temp 0, 30 when that is 0).
    eastl::list<eastl::pair<cXObject *, int>, eastl::allocator> mApplied; // 0x08  name ours

    // Wii: m_TileVector, one 16-byte vector shared by the class (Wii 0x8048E0B8 and on).
    static PassiveInfluenceTileVector m_TileVector;

    cXObject *GetObject();
    int GetType();
    PassiveInfluenceTileVector *GetTileVector();
    ~PassiveInfluencePortal(); // 0x1DB1A0
};

#endif
