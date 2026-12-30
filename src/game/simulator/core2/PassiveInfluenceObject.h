#ifndef GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEOBJECT_H
#define GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEOBJECT_H

// The vtable stays an external symbol, so the rebuild links the game's copy at 0x4B7440.
#pragma interface

#include "common/types.h"
#include "game/simulator/core2/PassiveInfluenceItem.h"

// Wii: PassiveInfluenceObject, an object's own influence with its own tiles.
class PassiveInfluenceObject : public PassiveInfluenceItem {
public:
    cXObject *mObject;                      // 0x04
    PassiveInfluenceTileVector mTileVector; // 0x08  Wii: GetTileVector
    s8 mShape;                              // 0x18  names ours; CalculateAffectedArea, 5 for none
    s8 mDistance;                           // 0x19
    s8 mFlags;                              // 0x1a
    s8 field_0x1b;                          // 0x1b  matched with the target's 0x18

    cXObject *GetObject();
    int GetType();
    PassiveInfluenceTileVector *GetTileVector();
    ~PassiveInfluenceObject();
};

#endif
