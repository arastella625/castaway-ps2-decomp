#ifndef GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEMOVABLE_H
#define GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEMOVABLE_H

// The vtable stays an external symbol, so the rebuild links the game's copy at 0x4B74A0.
#pragma interface

#include "common/types.h"
#include "game/simulator/core2/PassiveInfluenceItem.h"
#include "game/simulator/core2/PassiveInfluenceTileVector.h"
#include "game/simulator/core2/TypedMotiveInc.h"

// Wii: PassiveInfluenceMovable: a moving object's influence. Its tiles are the class's shared
// m_TileVector; its destructor (0x1DAB70) also frees a vector of 16-byte Wii TypedMotiveInc at +8.
class PassiveInfluenceMovable : public PassiveInfluenceItem {
public:
    cXObject *mObject; // 0x04
    eastl::vector<TypedMotiveInc, eastl::allocator> mMotives; // 0x08  as PassiveInfluencePerson's
    int mDistance; // 0x18  names ours, from AddObjectToMap
    int mFlag10;   // 0x1c  bit 4 of its flags

    // Wii: m_TileVector, one 16-byte vector shared by the class (Wii 0x8048E0B8 and on).
    static PassiveInfluenceTileVector m_TileVector;

    cXObject *GetObject();
    int GetType();
    PassiveInfluenceTileVector *GetTileVector();
    ~PassiveInfluenceMovable(); // 0x1DAB70
};

#endif
