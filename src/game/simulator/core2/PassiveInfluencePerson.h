#ifndef GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEPERSON_H
#define GAME_SIMULATOR_CORE2_PASSIVEINFLUENCEPERSON_H

// The vtable stays an external symbol, so the rebuild links the game's copy at 0x4B7470.
#pragma interface

#include "common/types.h"
#include "game/simulator/core2/PassiveInfluenceItem.h"
#include "game/simulator/core2/PassiveInfluenceTileVector.h"
#include "game/simulator/core2/TypedMotiveInc.h"

// Wii: PassiveInfluencePerson, a Sim's own influence with its own tiles. The Wii build has
// GetObject in game/animation, but the PS2 bodies (0x1DAEC8 to 0x1DAED8) sit between
// PassiveInfluenceMovable's and PassiveInfluenceObject's, in the core2 unity file. Vtable
// 0x4B7470: GetObject, GetType, GetTileVector, then the destructor (0x1DAD08).
class PassiveInfluencePerson : public PassiveInfluenceItem {
public:
    cXObject *mObject;                      // 0x04
    PassiveInfluenceTileVector mTileVector; // 0x08
    s8 mShape;                              // 0x18  names ours; CalculateAffectedArea, 5 for none
    s8 mDistance;                           // 0x19
    s8 mKind;                               // 0x1a
    u8 mFlags;                              // 0x1b  bit 0 not its holder, 1 nobody while it is held
    const class AnimRef *mSkillName;        // 0x1c  PassiveInfluenceSystem::SetSkillNameID; name ours
    // What it does to its Sim's motives (PassiveInfluenceSystem::SetInfluenceMotiveDelta).
    eastl::vector<TypedMotiveInc, eastl::allocator> mMotives; // 0x20  name ours

    // Wii's names, inlined on PS2.
    int NoEffectToHolder() const { return mFlags & 1; }
    int NoEffectWhenHeld() const { return (mFlags >> 1) & 1; }
    cXObject *GetObject();
    int GetType();
    PassiveInfluenceTileVector *GetTileVector();
    ~PassiveInfluencePerson(); // 0x1DAD08
};

#endif
