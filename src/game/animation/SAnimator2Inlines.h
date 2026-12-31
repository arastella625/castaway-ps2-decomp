#ifndef GAME_ANIMATION_SANIMATOR2INLINES_H
#define GAME_ANIMATION_SANIMATOR2INLINES_H

// SAnimator2's helpers that PS2 inlines in more than one of its files.

#include "common/FastSqrt.h"
#include "engine/resource/ERAnim.h"
#include "game/animation/AwarenessManager.h"
#include "game/animation/SAnimator2.h"
#include "game/animation/SmoothRoute.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/animation/TweakTools.h"
#include "engine/manager/EAnimManager.h"
#include "game/animation/AnimProps.h"
#include "game/simulator/core/Interaction.h"

extern "C" f32 atan2f(f32 y, f32 x);
extern "C" f32 fabsf(f32 x); // abs.s here, unlike CallFabsf

// Wii: DetachMonitoredTrack, which PS2 also has as a function.
inline void SAnimator2::DetachMonitoredTrackInline()
{
    mESim->mAnimController.SetTrackBlendSmooth(mMonitoredTrack, 0.0f, BlendingTweakTool::kFastRemoveBlendTime, 0.01f);
    mMonitoredTrack = 0;
}

// Wii: getPersonDirection. The object's eighth of a turn, variable 1, in radians.
inline f32 SAnimator2::getPersonDirectionInline()
{
    f32 direction = (f32)mPerson->mVars[1] - 2.0f;
    direction *= -0.7853982f;
    if (direction < -3.1415927f)
        direction += 6.2831855f;
    if (direction > 3.1415927f)
        direction -= 6.2831855f;
    return direction;
}

// Wii: EVec2's Magnitude and MagnitudeSquared.
static inline f32 MagnitudeSquared(const EVec2 &v) { return v.x * v.x + v.y * v.y; }
static inline f32 Magnitude(const EVec2 &v) { return fastsqrtf(v.x * v.x + v.y * v.y); }

// Wii: getDesiredDir, which PS2 also has as a function.
inline f32 SAnimator2::getDesiredDirInline()
{
    EVec2 offset;
    int node = mCurDestNode;
    if (node == 0) {
        offset.x = (*mRoute)[mCurDestNode + 1].mX - (*mRoute)[mCurDestNode].mX;
        offset.y = (*mRoute)[mCurDestNode + 1].mY - (*mRoute)[mCurDestNode].mY;
        mAnimFlags |= 0x20000000;
    } else {
        offset.x = (*mRoute)[mCurDestNode].mX - (*mRoute)[mCurDestNode - 1].mX;
        offset.y = (*mRoute)[mCurDestNode].mY - (*mRoute)[mCurDestNode - 1].mY;
        if (IsSmoothRouteEnabled()) {
            if (Magnitude(offset) > 5.0f) {
                offset.x = (*mRoute)[mCurDestNode].mX - mPos.x;
                offset.y = (*mRoute)[mCurDestNode].mY - mPos.y;
                mAnimFlags &= ~0x20000000;
            } else {
                mAnimFlags |= 0x20000000;
            }
        }
    }
    f32 direction;
    if (offset.x > -0.001f && offset.x < 0.001f && offset.y > -0.001f && offset.y < 0.001f) {
        direction = mRealDir;
    } else {
        direction = atan2f(-offset.y, offset.x);
        if (mFollowStage == 4) {
            direction += 0.3926991f;
            direction = CallFloorf(direction * 1.2732395f) * 0.7853982f;
        }
    }
    return direction;
}

// Wii: setAwarenessFollowEnd, which PS2 also has as a function.
inline void SAnimator2::setAwarenessFollowEndInline()
{
    mSpeed = 0.0f;
    mFollowStage = 8;
    mAnimFlags &= ~0x5e;
    if (mFollowMode != 1)
        field_0x160 = mRealDir;
    else
        field_0x160 = getDesiredDirInline();
}

// Wii: getAnimDuration. In two statements, by the nops before the division.
inline f32 SAnimator2::getAnimDuration(ERAnim *anim)
{
    f32 duration = 0.0f;
    if (anim) {
        duration = anim->field_0x18 - 1;
        duration /= anim->mSettings.field_0x0;
    }
    return duration;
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
inline int SAnimator2::InitializeInline(cXPerson *person)
{
    mPerson = person;
    mAnimFlags &= ~1;
    mIdleFlags = 0;
    mESim = (ESim *)person->mESimPerson;
    mRoute = (TileList *)&person->mPath;
    mSmoothRoute = new SmoothRouteInterpolator(this);
    field_0x678 = -10000.0f;
    mRealDir = 0.0f;
    mPlayRate = 1.0f;
    mPauseMultiplier = 1.0f;
    mSpeedRatio = 0.0f;
    mSpeed = 0.0f;
    field_0x1c4 = 2;
    field_0x1c8 = 0;
    SetIdleInitialized(false);
    field_0x210 = 0;
    mMoodClip = 0;
    mMainClip = 0;
    mResumeClip = 0;
    mResume = 0;
    mLowMotive = 0;
    mIdleMotive = 0;
    mSnapToGrid = 0;
    mPendingAnimID = 0;
    mAwareness->Init(this, &mESim->mAnimController);
    return 1;
}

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

// How much lower the Sim this one is interacting with stands.
inline f32 SAnimator2::GetSocialModeDelta()
{
    f32 delta = 0.0f;
    if (!IsIKEnabled())
        return delta;
    cXObject *object = mPerson->GetCurrentAction()->GetIconObject();
    if (object && object->GetPerson()) {
        f32 offset = ComputeOffset();
        cXPerson *person = object->GetPerson();
        if (person) {
            f32 other = ((SAnimator2 *)person->mAnimator)->ComputeOffset();
            if (other < offset)
                delta = offset - other;
        }
    }
    return delta;
}

inline f32 SAnimator2::GetIKLeftRightDelta()
{
    return fabsf(mFootHeights[1] - mFootHeights[3]);
}

// Wii: GetIKFrontBackDelta and IsFrontBoneLower.
inline f32 SAnimator2::GetIKFrontBackDelta()
{
    return fabsf(mFootHeights[0] - mFootHeights[2]);
}

inline bool SAnimator2::IsFrontBoneLower()
{
    if (mFootHeights[0] < mFootHeights[2])
        return true;
    return false;
}

// Wii: IsLeftBoneLower, which PS2 also has as a function.
inline bool SAnimator2::IsLeftBoneLowerInline()
{
    if (mFootHeights[1] < mFootHeights[3])
        return true;
    return false;
}

// Whether the lowest of the four heights is a front or a back foot's.
inline bool SAnimator2::IsFrontBackLower()
{
    f32 lowest = 30.0f;
    int index = 0;
    for (u32 i = 0; i < 4; i++) {
        if (mFootHeights[i] < lowest) {
            lowest = mFootHeights[i];
            index = i;
        }
    }
    switch (index) {
    case 0:
    case 2:
        return true;
    case 1:
    case 3:
        return false;
    }
    return false;
}

// Wii: loadSkillAnim. 1 when the clip is there, 2 when it had to be asked for.
inline long SAnimator2::loadSkillAnim(const AnimRef *ref)
{
    if (!ref)
        return 1;
    u32 id = ref->mId;
    if (id && !_animman.IsLoaded(id)) {
        mPendingAnimID = id;
        PreloadEvents(ref);
        _animman.AddRefAsync(id);
        mNumPendingAnims++;
        return 2;
    }
    return 1;
}

// -1, 0 or 1. Name ours.
inline f32 SignOf(f32 x)
{
    return 0.0f == x ? 0.0f : (x < 0.0f ? -1.0f : 1.0f);
}

// Wii: setPersonDirection, which PS2 also has as a function.
inline void SAnimator2::setPersonDirectionInline(f32 direction)
{
    int eighth = (int)CallFloorf((0.3926991f - direction) * 1.2732395f);
    eighth += 2;
    while (eighth < 0)
        eighth += 8;
    eighth %= 8;
    mPerson->mVars.WriteVar(1, eighth);
}

// What the game does with the node count before it hands a track a table of 58 weights is lost:
// only the load of the pointer that GetNodeCount tests is left. A clamp to the table's size gives
// that load; the count alone, or a comparison with it, gives none. Name ours.
inline void SAnimator2::CountBlendNodes()
{
    int count = mESim->mAnimController.GetNodeCount();
    if (count > 58)
        count = 58;
}

// Wii: GetMotiveMag, a motive from -100 to 100 as 0 to 1.
inline f32 SAnimator2::GetMotiveMag(f32 motive)
{
    f32 mag = (motive + 100.0f) * 0.005f;
    return mag >= 0.0f ? mag <? 1.0f : 0.0f;
}

// A clip's last frame, the word at 0x14 of its resource.
inline int GetLastFrame(const AnimRef *ref)
{
    ERAnim *anim = (ERAnim *)_animman.GetRef(ref->mId);
    return anim ? (int)anim->field_0x14 : 0;
}

// True once the clip's events have all been processed and handed over.
inline bool SAnimator2::MakeSureAllAnimEventsAreDoneInline(const AnimRef *ref, int &frame)
{
    int last = GetLastFrame(ref);
    if (last >= mEventFrame) {
        processEvents(ref, frame, -1, ((int)mAnimFlags >> 8) & 1, false);
        frame = last + 1;
    }
    return mAnimEvents.size() == 0;
}

// Wii: cXPerson's GetIdleState and IsIdling. Only a getter that returns GetPersonData's s16 as an
// s16 again leaves the game's second sign extension; cXPerson.h's GetIdleState reads the array.
inline s16 GetIdleStateInline(const cXPerson *person)
{
    return person->GetPersonData(0);
}

inline bool IsIdlingInline(const cXPerson *person)
{
    bool idle = false;
    if (GetIdleStateInline(person) == 0 || GetIdleStateInline(person) == 3)
        idle = true;
    return idle;
}

// The clip for the current gait: run, a low-motive walk if its clip has loaded, or the walk.
// Ghosts have their own two.
inline void SAnimator2::getWalkRunSkillIDInline(const AnimRef *&ref, bool &scaled)
{
    scaled = false;
    if (mWalkRunStyle == 3) {
        if (mPerson->IsGhost()) {
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x4a), ref, scaled);
        } else {
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x12), ref, scaled);
            if (!_animman.GetRef(ref->mId))
                GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x14), ref, scaled);
        }
    } else if (mWalkRunStyle == 4) {
        if (mPerson->IsGhost()) {
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x4a), ref, scaled);
        } else {
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x3b), ref, scaled);
            if (!_animman.GetRef(ref->mId))
                GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x14), ref, scaled);
        }
    } else if (mWalkRunStyle == 1 || mWalkRunStyle == 9 || mWalkRunStyle == 2) {
        if (mPerson->IsGhost())
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x49), ref, scaled);
        else
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x15), ref, scaled);
    } else {
        if (mPerson->IsGhost()) {
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x4a), ref, scaled);
        } else {
            switch (mLowMotive) {
            case 5:
                GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x12), ref, scaled);
                if (!_animman.GetRef(ref->mId))
                    GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x14), ref, scaled);
                break;
            case 9:
                GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x3b), ref, scaled);
                if (!_animman.GetRef(ref->mId))
                    GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x14), ref, scaled);
                break;
            default:
                GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x14), ref, scaled);
                break;
            }
        }
    }
}

#endif
