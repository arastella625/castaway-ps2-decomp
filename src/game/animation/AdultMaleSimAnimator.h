#ifndef GAME_ANIMATION_ADULTMALESIMANIMATOR_H
#define GAME_ANIMATION_ADULTMALESIMANIMATOR_H

#pragma interface

#include "game/animation/AdultSimAnimator.h"

// Wii: AdultMaleSimAnimator (PS2 vtable 0x4A7FB8): its destructor and Initialize are its own.
class AdultMaleSimAnimator : public AdultSimAnimator {
public:
    virtual ~AdultMaleSimAnimator();
    virtual int Initialize(cXPerson *person);

    // Called with no object by CreateASimBaseState::Startup, on Wii and PS2.
    static void UpdateTranslationBones(EAnimController &controller, bool enable); // 0x1213E8
    static void CreateBoneTranslationTable(); // 0x10ECD0

    // Wii's names: the bones UpdateTranslationBones moves, and by how much.
    static int s_BoneTranslationIds[6];     // 0x5B7788
    static EVec3 s_BoneTranslationData[6];  // 0x50A920
};

#endif
