#ifndef GAME_ANIMATION_ADULTSIMANIMATOR_H
#define GAME_ANIMATION_ADULTSIMANIMATOR_H

#pragma interface

#include "game/animation/SAnimator2.h"

// Wii: AdultSimAnimator, a grown-up Sim's animator (PS2 vtable 0x4A8458). The female animator's
// destructor (0x1212E8, vtable 0x4A8208) calls this class's (0x1214B8) as its base's, which
// tells the two tables apart. Its overrides, in slot order, are the Wii's.
class AdultSimAnimator : public SAnimator2 {
public:
    // Wii's names: the animations ESim::InitAnimation loads.
    static const u32 s_lRequiredAnimations[];  // 0x4A7718
    static const u32 s_nNumRequiredAnimations; // 0x4A77A0

    static void InitStaticAnimationElements(); // 0x10FC18
    virtual ~AdultSimAnimator();
    virtual int Initialize(cXPerson *person);
    virtual void DrawCensor(ERC *erc);
    virtual void handleMoodAnimations();
    virtual void lockHandsUpCarryNodes();
    virtual void lockCarryArmNodes(f32 *weights, EACTrack *track);
    virtual void lockCarryArmNodes(f32 *weights, int a);
    virtual f32 GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style);
    virtual void selectIdleOverlay();
    virtual void startCarry();
    virtual long CarryBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref, StackElem *elem);
    virtual void SetFXNodeArrayBlendFactor(EACTrack *track);
    virtual void GetAllIKBoneIndices(SAnimator2::eIKBones bones, u32 &a, u32 &b, u32 &c);

    inline void LoadCarryAsync();
    inline bool CheckPendingCarryAnimation(const AnimRef *&ref, bool &mirrored);

    // Wii's names: a weight for each bone, for SetTrackBlendFactors.
    static f32 s_RightArmCarryIndexArray[]; // 0x5B77A0
    static f32 s_LeftArmCarryIndexArray[]; // 0x5B7888
    static f32 s_DualArmCarryIndexArray[]; // 0x5B7970
    static f32 s_HeadIndexArray[];         // 0x5B7A58
    static f32 s_FXNodeIndexArray[];       // 0x5B7B40
    static f32 s_UpperBodyIndexArray[];    // 0x5B7C28
};

// Wii: AdultFemaleSimAnimator (PS2 vtable 0x4A8208): only its destructor is its own.
class AdultFemaleSimAnimator : public AdultSimAnimator {
public:
    virtual ~AdultFemaleSimAnimator();
};

#endif
