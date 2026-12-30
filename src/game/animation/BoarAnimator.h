#ifndef GAME_ANIMATION_BOARANIMATOR_H
#define GAME_ANIMATION_BOARANIMATOR_H

#pragma interface

#include "game/animation/SAnimator2.h"

// Wii: BoarAnimator, the wild boar's animator (PS2 vtable 0x4A7B18). Its overrides, in slot
// order, are the Wii's; the PS2 table replaces the same slots.
class BoarAnimator : public SAnimator2 {
public:
    // Wii's names: the animations ESim::InitAnimation loads.
    static const u32 s_lRequiredAnimations[];  // 0x4A79C0
    static const u32 s_nNumRequiredAnimations; // 0x4A79F0

    static void InitStaticAnimationElements(); // 0x123A50
    static f32 s_RightArmCarryIndexArray[]; // 0x5B7DF8

    virtual ~BoarAnimator();
    virtual int Initialize(cXPerson *person);
    virtual void Update();
    virtual void DrawCensor(ERC *erc);
    virtual f32 GetZRotation();
    virtual f32 GetXRotation();
    virtual int rotateAnimation(f32 time, f32 desired, f32 delta);
    virtual void handleMoodAnimations();
    virtual f32 GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style);
    virtual f32 GetMinWalkTurnRadius() const;
    virtual void UpdateSimDirection(f32 direction);
    virtual f32 GetWalkToRunDistance();
    virtual f32 GetRunToWalkDistance();
    virtual void setMovementVelocityFromAnimation();
    virtual long CarryBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref, StackElem *elem);
    virtual bool IsSmoothRouteEnabled();
    virtual void GetAllIKBoneIndices(SAnimator2::eIKBones bones, u32 &a, u32 &b, u32 &c);
    virtual f32 GetFrontBackMulFactorForRaycast();
    virtual f32 ComputeOffset();
    virtual void AdjustIKTargetHeight(IKData *data, EMat4 &mat);
};

#endif
