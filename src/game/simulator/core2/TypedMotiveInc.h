#ifndef GAME_SIMULATOR_CORE2_TYPEDMOTIVEINC_H
#define GAME_SIMULATOR_CORE2_TYPEDMOTIVEINC_H

#include "common/types.h"

class cXPerson;

// Wii: TypedMotiveInc, what an influence does to one motive, 0x10 bytes. The getters' names are
// Wii's; ShouldMotiveBeApplied has them inline.
struct TypedMotiveInc {
    u32 mMotive; // 0x00  names ours, all three, from SetInfluenceMotiveDelta's arguments
    f32 mDelta;  // 0x04
    f32 mLimit;  // 0x08
    u8 mFlags;   // 0x0c  bit 0 people, 1 dogs, 2 cats, 3 sleeping Sims too

    TypedMotiveInc(u32 motive, f32 delta, f32 limit, s8 flags)
        : mMotive(motive), mDelta(delta), mLimit(limit), mFlags(flags)
    {
    }
    int GetAffectPerson() const { return mFlags & 1; }
    int GetAffectDog() const { return (mFlags >> 1) & 1; }
    int GetAffectCat() const { return (mFlags >> 2) & 1; }
    int GetAffectSleepingSims() const { return (mFlags >> 3) & 1; }

    int ShouldMotiveBeApplied(cXPerson *person); // 0x1DC5A0
};

#endif
