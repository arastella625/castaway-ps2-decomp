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
    static f32 s_RightArmCarryIndexArray[]; // 0x5B7D10

    u32 pad_0x884[3];
    int mSitting;   // 0x890  Wii: a byte at 0x86c, as IsCurrentlySitting last said. Name ours
    u32 mIdleCount; // 0x894  idles since it last sat down or stood up. Name ours

    virtual ~ChimpAnimator();
    virtual int Initialize(cXPerson *person);
    virtual void Update();
    virtual long TryAnimate(StackElem *elem, const AnimateNewParam *param);
    virtual void DrawCensor(ERC *erc);
    virtual f32 GetZRotation();
    virtual int rotateAnimation(f32 time, f32 desired, f32 delta);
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

    // Wii's names.
    bool IsCurrentlySitting();                   // 0x114650
    bool IsInSitToStandTransition(bool &done);   // 0x122E10
    inline bool IsInSitToStandTransitionInline(bool &done);
    StdAnimIdx SelectRandomIdleStand(bool sat);  // 0x122D10
    StdAnimIdx SelectRandomIdleSit(bool stood);  // 0x122CC8
};

#endif
