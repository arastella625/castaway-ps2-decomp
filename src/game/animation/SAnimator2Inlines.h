#ifndef GAME_ANIMATION_SANIMATOR2INLINES_H
#define GAME_ANIMATION_SANIMATOR2INLINES_H

// SAnimator2's helpers that PS2 inlines in more than one of its files.

#include "engine/resource/ERAnim.h"
#include "game/animation/AwarenessManager.h"
#include "game/animation/SAnimator2.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/animation/TweakTools.h"

// Wii: DetachMonitoredTrack, which PS2 also has as a function.
inline void SAnimator2::DetachMonitoredTrackInline()
{
    mESim->mAnimController.SetTrackBlendSmooth(mMonitoredTrack, 0.0f, BlendingTweakTool::kFastRemoveBlendTime, 0.01f);
    mMonitoredTrack = 0;
}

// Wii: SetIdleAnimPlaybackParameters. Every idle but one loops.
inline void SAnimator2::SetIdleAnimPlaybackParameters(EACTrack *track)
{
    if (track) {
        mESim->mAnimController.SetTrackSpeed(track, mPlayRate);
        if (track->mAnim->GetResId() != 0xbe5c96f1)
            track->field_0x11 = 0;
    }
}

// Wii: getIndexOfPropID. Where the prop is in mProps, or -1.
inline int SAnimator2::getIndexOfPropID(u32 id)
{
    int index = -1;
    for (int i = 0; i < (int)mProps.size(); i++) {
        if (mProps[i]->mId == id) {
            index = i;
            break;
        }
    }
    return index;
}

// Starts turning toward something the Sim is aware of, `angle` away from where it faces.
inline void SAnimator2::setAwarenessFollowStart(f32 angle)
{
    mFollowStage = 6;
    mAnimFlags &= ~0x7e;
    mESim->mAnimController.BlendAllOutgoingTracks(0.0f, 0.1f, true);
    mMonitoredTrack = 0;
    field_0x160 = angle + mRealDir;
    while (field_0x160 < -3.1415927f)
        field_0x160 += 6.2831855f;
    while (field_0x160 > 3.1415927f)
        field_0x160 -= 6.2831855f;
}

// Motive 5 or 9, whichever is lower, when it is under kLowMotiveValue (-85); 0 otherwise, and
// for a Sim that wades, carries with direct control, or is an animal.
inline int SAnimator2::shouldUseLowMotiveWalkInline()
{
    if (mPerson->IsCarryingDCObject())
        return 0;
    if (mLocomotionState == 1)
        return 0;
    if (mPerson->IsChimp() || mPerson->IsBoar())
        return 0;
    f32 low = MiscTweakTool::kLowMotiveValue;
    int motive = 5;
    f32 value = mPerson->GetMotive(5);
    if (mPerson->GetMotive(9) <= value) {
        value = mPerson->GetMotive(9);
        motive = 9;
    }
    if (value >= low)
        motive = 0;
    return motive;
}

inline f32 SAnimator2::getDeltaDirInline(f32 direction)
{
    f32 delta = direction - mRealDir;
    while (delta > 3.1415927f)
        delta -= 6.2831855f;
    while (delta < -3.1415927f)
        delta += 6.2831855f;
    if (CallFabsf(delta) < 0.0001f)
        delta = 0.0f;
    return delta;
}

// Wii: checkParticleCleanup. Bits 16 and 17: the clip or the overlay clip was swapped.
inline void SAnimator2::checkParticleCleanup()
{
    if (mAnimFlags & 0x10000) {
        cleanupParticlesDelayed(&mParticles);
        mAnimFlags &= ~0x10000;
    }
    if (mAnimFlags & 0x20000) {
        cleanupParticlesDelayed(&mFXParticles);
        mAnimFlags &= ~0x20000;
    }
}

// SAnimator2::Update, which the chimp's and the boar's call and PS2 inlines there.
inline void SAnimator2::UpdateInline()
{
    UpdateCheckDrawCurtain();
    UpdateSetTimeMultiplier();
    adjustAnimationPlayRates();
    mAwareness->AwarenessCheck(mAnimState);
    updateMovementState();
    checkParticleCleanup();
    UpdateProcessSkillEvents();
    if (mFollowMode == 0)
        mSpeedRatio = 0.0f;
    updateCarryAnimation();
    updateRenderAnimation();
    updateIKAnimation();
    updateRenderModels();
    updateCensor();
    UpdateAnimationValidity();
}

#endif
