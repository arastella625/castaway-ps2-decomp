#ifndef GAME_ANIMATION_CHIMPANIMATOR_H
#define GAME_ANIMATION_CHIMPANIMATOR_H

#pragma interface

#include "game/animation/SAnimator2.h"

// Wii: ChimpAnimator, the chimp's animator (PS2 vtable 0x4A7D68). Its overrides, in slot order,
// are the Wii's; the PS2 table replaces the same slots.
class ChimpAnimator : public SAnimator2 {
public:
    // Wii's names: the animations ESim::InitAnimation loads.
    static const u32 s_lRequiredAnimations[];  // 0x4A7958
    static const u32 s_nNumRequiredAnimations; // 0x4A79A8

    static void InitStaticAnimationElements(); // 0x122B28
    virtual ~ChimpAnimator();
    virtual void Initialize(cXPerson *person);
    virtual void Update();
    virtual long TryAnimate(StackElem *elem, const AnimateNewParam *param);
    virtual void DrawCensor(ERC *erc);
    virtual f32 GetZRotation();
    virtual void rotateAnimation(f32 x, f32 y, f32 z);
    virtual void handleSitToIdleAnimation();
    virtual void handleMoodAnimations();
    virtual void lockCarryArmNodes(f32 *weights, EACTrack *track);
    virtual void lockCarryArmNodes(f32 *weights, int a);
    virtual f32 GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style);
    virtual f32 GetMinWalkTurnRadius() const;
    virtual void UpdateSimDirection(f32 direction);
    virtual f32 GetWalkToRunDistance();
    virtual f32 GetRunToWalkDistance();
    virtual void setMovementVelocityFromAnimation();
    virtual StdAnimIdx selectRandomIdle();
    virtual long CarryBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref, StackElem *elem);
    virtual bool IsPlayingSittingAnim();
    virtual bool IsSmoothRouteEnabled();
    virtual void GetAllIKBoneIndices(SAnimator2::eIKBones bones, u32 &a, u32 &b, u32 &c);
    virtual void AdjustIKTargetHeight(IKData *data, EMat4 &mat);
};

#endif
