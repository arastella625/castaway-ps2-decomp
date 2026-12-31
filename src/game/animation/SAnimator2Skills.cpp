#include "game/animation/SAnimator2.h"

#include "common/EGlobal.h"
#include "engine/manager/EAnimManager.h"
#include "game/animation/AwarenessManager.h"
#include "game/animation/LowMotiveAnim.h"
#include "game/animation/SAnimator2Inlines.h"
#include "game/ISimInstance.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core2/cXPerson.h"

// Playing clips: which one an Animate primitive names, the idles, and the events a clip has as
// it plays.

// Runs the events of the frames that have passed since the last update, for the main clip and
// for the overlay.
void SAnimator2::UpdateProcessSkillEvents()
{
    if (!mCurAnim && !mFXAnim)
        return;
    f32 frames = 1000.0f * _dt * mPauseMultiplier;
    if (mESim->mAnimController.GetTrackSpeed((eTrackFlags)0x20000) >= 0.0f)
        frames *= mESim->mAnimController.GetTrackSpeed((eTrackFlags)0x20000);
    else
        frames *= -mESim->mAnimController.GetTrackSpeed((eTrackFlags)0x20000);
    if (mCurAnim) {
        ERAnim *anim = (ERAnim *)_animman.GetRef(mCurAnim->mId);
        int length = 0;
        if (anim)
            length = anim->field_0x14;
        field_0x17c += frames;
        int count = (int)field_0x17c;
        field_0x17c -= (f32)count;
        if (count) {
            processEvents(mCurAnim, mEventFrame, count, ((int)mAnimFlags >> 8) & 1, false);
            mEventFrame += count;
        }
        if (mESim->mAnimController.ExecutingTrackIsLooping() && mEventFrame > length) {
            count = mEventFrame + count - length;
            mEventFrame = 0;
            field_0x17c = (f32)count;
            processEvents(mCurAnim, 0, count, ((int)mAnimFlags >> 8) & 1, false);
        }
    }
    if (mFXAnim) {
        if (mESim->mAnimController.IsTrackValid((eTrackFlags)0x8000)) {
            int count = (int)frames;
            if (count) {
                processEvents(mFXAnim, *(int *)&mAnimTime, count, ((int)mAnimFlags >> 9) & 1, true);
                *(int *)&mAnimTime += count;
            }
        } else {
            MakeSureAllAnimEventsAreDone(mFXAnim, *(int *)&mAnimTime);
            cleanupParticlesDelayed(&mFXParticles);
            mFXAnim = 0;
            mAnimFlags &= ~0x20000;
        }
    }
}

// The clip that an Idle primitive names: a number, or a parameter that holds it, in one of four
// tables. -1 on an error.
long SAnimator2::resolveSkillForPrimitive(StackElem *elem, const IdleAnimateParam *param,
                                          const AnimRef *&ref, bool &mirrored)
{
    mirrored = false;
    ref = 0;
    int index = param->mAnim;
    cXObject *object;
    if (param->GetUsesStackVarForAnimID()) {
        TREE_CHECK(mPerson, index >= 0 && index < elem->mNumParams, 8, return -1);
        index = elem->GetParams()[index];
        object = mPerson->GetObjectFromID(elem->mStackObject);
    } else {
        object = mPerson->GetControllingObject();
    }
    switch (param->mSource) {
    case 0:
        TREE_CHECK(mPerson, object, 0x17, return -1);
        if (GetObjectAnimRef(object, mPerson, index, param->GetAnimTableIndex() == 5, ref, mirrored) == -1)
            return -1;
        break;
    case 2:
        if (GetPersonStockAnimRef(mPerson, index, ref) == -1)
            return -1;
        break;
    case 1:
        if (GetGlobalAnimRef(mPerson, index, ref) == -1)
            return -1;
        break;
    case 3:
        if (GetMiscAnimRef(mPerson, index, ref, mirrored) == -1)
            return -1;
        break;
    }
    return 1;
}

// The same for an Animate primitive.
long SAnimator2::resolveSkillForPrimitive(StackElem *elem, const AnimateNewParam *param,
                                          const AnimRef *&ref, bool &mirrored)
{
    mirrored = false;
    ref = 0;
    int index = param->mAnim;
    cXObject *object;
    if (param->GetUsesStackVar()) {
        TREE_CHECK(mPerson, index >= 0 && index < elem->mNumParams, 8, return -1);
        index = elem->GetParams()[index];
        object = mPerson->GetObjectFromID(elem->mStackObject);
    } else {
        object = mPerson->GetControllingObject();
    }
    switch (param->mSource) {
    case 0:
        TREE_CHECK(mPerson, object, 0x17, return -1);
        if (GetObjectAnimRef(object, mPerson, index, param->mTableIndex == 5, ref, mirrored) == -1)
            return -1;
        break;
    case 2:
        if (GetPersonStockAnimRef(mPerson, index, ref) == -1)
            return -1;
        break;
    case 1:
        if (GetGlobalAnimRef(mPerson, index, ref) == -1)
            return -1;
        break;
    case 3:
        if (GetMiscAnimRef(mPerson, index, ref, mirrored) == -1)
            return -1;
        break;
    }
    return 1;
}

// The clip for a Sim that stands about: a low motive's, or the plain one. After enough plain ones
// it asks for one of three long idles, and gives that once the clip has loaded.
StdAnimIdx SAnimator2::selectRandomIdle()
{
    u8 index = GetLocomotionAnimIndex((StdAnimIdx)0x46);
    int motive = shouldUseLowMotiveIdle();
    if (motive) {
        if (mLongIdle)
            UnloadPendingLongIdleAnim();
        if (mIdleMotive && mIdleMotive != motive)
            UnloadOptionalIdleAnim();
        mIdleMotive = motive;
        switch (mIdleMotive) {
        case 5:
            index = 0x3c;
            break;
        case 9:
            index = 0x3a;
            break;
        case 7:
            index = 0x3e;
            break;
        case 8:
            index = 0x3f;
            break;
        case 14:
            index = 0x40;
            break;
        case 15:
            index = 0x3d;
            break;
        default:
            index = 3;
            break;
        }
    } else {
        UnloadOptionalIdleAnim();
        mAnimFlags &= ~0x4000000;
        if (!(mESim->mAnimController.ExecutingFlags() & 0x21)) {
            UnloadPendingLongIdleAnim();
        } else {
            const AnimRef *ref;
            bool mirrored;
            if (mLongIdle) {
                GetStdAnimRef(mPerson, (StdAnimIdx)mLongIdle, ref, mirrored);
                if (_animman.GetRef(ref->mId)) {
                    if (mAnimFlags & 0x80000)
                        _animman.DelRef(ref->mId, 1);
                    index = mLongIdle;
                    mLongIdle = 0;
                    field_0x1c8 = 0;
                    mAnimFlags |= 0x4000000;
                    mAnimFlags &= ~0x80000;
                    return (StdAnimIdx)index;
                }
                if (!(mAnimFlags & 0x80000)) {
                    _animman.AddRefAsync(ref->mId);
                    mAnimFlags |= 0x80000;
                }
            } else if (field_0x1c8 >= MiscTweakTool::kReselectIdleCount - 1) {
                mLongIdle = (u8)rand() % 3u;
                if (mLongIdle == 1 ||
                    (mLongIdle == 0 && mPerson->IsMale() &&
                     (mPerson->IsCarrying() || (mAnimFlags & 0x800) || mAwareness->IsAutoCarryActive())))
                    mLongIdle = GetLocomotionAnimIndex((StdAnimIdx)0x44);
                else if (mLongIdle == 0)
                    mLongIdle = GetLocomotionAnimIndex((StdAnimIdx)0x43);
                else
                    mLongIdle = GetLocomotionAnimIndex((StdAnimIdx)0x45);
                const AnimRef *ref;
                GetStdAnimRef(mPerson, (StdAnimIdx)mLongIdle, ref, mirrored);
                if (!_animman.GetRef(ref->mId)) {
                    _animman.AddRefAsync(ref->mId);
                    mAnimFlags |= 0x80000;
                }
            }
            field_0x1c8++;
        }
    }
    return (StdAnimIdx)index;
}

// Picks an idle for the state the person is in: 0 when there is none, 1 when its clip is
// loaded, 2 while it loads.
long SAnimator2::SelectAlgorithmicIdle(const AnimRef *&ref, bool &mirrored)
{
    int index = -1;
    if (mPendingAnimID) {
        if (!_animman.GetRef(mPendingAnimID))
            return 2;
        _animman.DelRef(mPendingAnimID, 1);
        mPendingAnimID = 0;
        mNumPendingAnims--;
    }
    mIdleState = mPerson->GetIdleState();
    switch (mIdleState) {
    case -1:
        break;
    case 0:
    case 3:
        index = selectRandomIdle();
        field_0x1d4 = 0.0f;
        break;
    case 1:
        index = GetLocomotionAnimIndex((StdAnimIdx)1);
        field_0x1d4 = 0.0f;
        break;
    case 2:
        index = GetLocomotionAnimIndex((StdAnimIdx)2);
        field_0x1d4 = 0.0f;
        break;
    case 4:
        index = GetLocomotionAnimIndex((StdAnimIdx)0x4d);
        field_0x1d4 = 0.0f;
        break;
    }
    if (index == -1)
        return 0;
    long result;
    if (!mIdleMotive) {
        GetStdAnimRef(mPerson, (StdAnimIdx)index, ref, mirrored);
        result = loadSkillAnim(ref);
    } else {
        ref = LoadOptionalIdleAnim(mirrored);
        if (_animman.GetRef(ref->mId))
            result = 1;
        else
            result = mAnimFlags & 0x100000 ? 2 : 1;
    }
    return result;
}

// The end of a route: starts an idle unless a clip is already playing, and puts the Sim on the
// route's last tile but one.
int SAnimator2::endFollowDone()
{
    int count = mRoute->size();
    if (!mPortalState && !mESim->mAnimController.IsTrackValid((eTrackFlags)1)) {
        bool mirrored;
        const AnimRef *ref;
        field_0x1c8 = 0;
        StdAnimIdx index = selectRandomIdle();
        if (mIdleMotive)
            LoadOptionalIdleAnim(mirrored);
        if (!(mAnimFlags & 0x100000)) {
            GetStdAnimRef(mPerson, index, ref, mirrored);
            f32 blend = BlendingTweakTool::kDefaultBlendTime;
            EACTrack *old = 0;
            if (mPerson->IsChimp() || mPerson->IsBoar() || mLocomotionState == 1) {
                mAnimFlags &= ~0x10000000;
                blend = 0.0f;
            }
            EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)1, ref->mId, -1, blend, &old);
            UpdateTrackScale(track, mirrored);
            if (mMonitoredTrack)
                DetachMonitoredTrackInline();
            mMonitoredTrack = old;
            SetSkillName(ref);
            SetIdleAnimPlaybackParameters(track);
        }
        selectIdleOverlay();
    }
    mFollowMode = 2;
    mAnimFlags &= ~0x60;
    if (count >= 2) {
        mPos.x = (*mRoute)[count - 2].mX;
        mPos.y = (*mRoute)[count - 2].mY;
    } else {
        mPos.x = mPerson->mTileX;
        mPos.y = mPerson->mTileY;
    }
    return 0;
}

// Moves a sidestepping Sim along its route, 1 at the end of it. In the clip the Sim only moves
// between two points of the step.
int SAnimator2::followSidestepUpdate(f32 &direction, f32 &delta, f32 time)
{
    int done = 0;
    int count = mRoute->size();
    if (mAnimFlags & 2) {
        if (mPlayRate * mPauseMultiplier >= 2.0f)
            mWalkRunStyle = 6;
        else if (mWalkRunStyle == 5 && mESim->mAnimController.GetTrackPos((eTrackFlags)0x20000) >
                                           DirectControlTweakTool::kSidestepStartMotionTrackPos)
            mWalkRunStyle = 6;
        else if (mWalkRunStyle == 6 && mESim->mAnimController.GetTrackPos((eTrackFlags)0x20000) >
                                           DirectControlTweakTool::kSidestepStopMotionTrackPos)
            mWalkRunStyle = 7;
        else if (mWalkRunStyle == 7 && mESim->mAnimController.GetTrackPos((eTrackFlags)0x20000) <=
                                           DirectControlTweakTool::kSidestepStartMotionTrackPos)
            mWalkRunStyle = 5;
    }
    if (mCurDestNode == 0)
        mCurDestNode = 1;
    while (time > 0.0f && mCurDestNode < count - 1) {
        if (mCurDestNode > mMinMovementIndex)
            sidestepAlongNode(time);
        if (time > 0.0f) {
            mCurDestNode++;
            direction = getDesiredDir();
            delta = getDeltaDirFromDesiredDir(direction);
        }
    }
    if (mCurDestNode >= count - 1) {
        done = 1;
        mSpeedRatio = 0.0f;
    } else {
        mSpeedRatio = delta;
    }
    return done;
}

// Shortens a free move, in sixteenths of a tile, to where the Sim meets a wall or an object.
void SAnimator2::CheckCollision(EVec2 &from, EVec2 &to)
{
    EVec2 hit;
    EVec2 start(from.y * 0.0625f, from.x * 0.0625f);
    EVec2 end(to.y * 0.0625f, to.x * 0.0625f);
    bool ghost = mPerson->IsGhost();
    f32 radius = DirectControlTweakTool::s_simRadius;
    if (CollisionMap::DoesCollideEnvironment(start, end, radius, true, ghost, true, hit, mESim->GetLastHit())) {
        end = hit;
        if (CollisionMap::DoesCollideEnvironment(start, end, radius, false, ghost, true, hit, mESim->GetLastHit()))
            end = hit;
    }
    if (!mPerson->IsGhost() && CollisionMap::DoesCollideObject(start, end, radius, true, hit)) {
        end = hit;
        if (CollisionMap::DoesCollideEnvironment(start, end, radius, false, ghost, true, hit, mESim->GetLastHit()))
            end = hit;
        if (CollisionMap::DoesCollideObject(start, end, radius, false, hit))
            end = hit;
    }
    to.x = 16.0f * end.y;
    to.y = 16.0f * end.x;
}

// An idle in place of the main clip: started when that has ended, dropped when `anim` is 0. 2
// while its clip loads.
long SAnimator2::BackgroundBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref)
{
    bool mirrored = false;
    if (anim == 0) {
        if (mESim->mAnimController.IsTrackValid((eTrackFlags)1))
            SetIdleInitialized(false);
        UpdateAnimationValidityInline();
        return 1;
    }
    if (mESim->mAnimController.IsTrackAnimComplete((eTrackFlags)0x20000)) {
        GetStdAnimRef(mPerson, selectRandomIdle(), ref, mirrored);
        if (!mIdleMotive) {
            long result = loadSkillAnim(ref);
            if (result != 1) {
                UpdateAnimationValidityInline();
                return result;
            }
        } else {
            ref = LoadOptionalIdleAnim(mirrored);
            if (mAnimFlags & 0x100000) {
                UpdateAnimationValidityInline();
                return 2;
            }
        }
        SetSkillName(ref);
        EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)1, ref->mId, -1, -1.0f, 0);
        UpdateTrackScale(track, mirrored);
        SetIdleAnimPlaybackParameters(track);
    }
    UpdateAnimationValidityInline();
    return 1;
}

// A clip over the main one, on a track of its own; the events left of the one before it are run
// first. 2 while the clip loads.
long SAnimator2::FXAnimationBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref, StackElem *elem)
{
    bool mirrored = false;
    if (anim == 0) {
        if (mESim->mAnimController.IsTrackValid((eTrackFlags)0x8000)) {
            mESim->mAnimController.SetTrackIntensity((eTrackFlags)0x8000, 0.0f);
            mAnimFlags |= 0x20000;
        }
        if (mFXAnim)
            MakeSureAllAnimEventsAreDoneInline(mFXAnim, *(int *)&mAnimTime);
        mFXAnim = 0;
        UpdateAnimationValidityInline();
        return 1;
    }
    long result = resolveSkillForPrimitive(elem, param, ref, mirrored);
    if (result == 1)
        result = loadSkillAnim(ref);
    if (result != 1) {
        UpdateAnimationValidityInline();
        return result;
    }
    if (mFXAnim) {
        mAnimFlags |= 0x20000;
        MakeSureAllAnimEventsAreDoneInline(mFXAnim, *(int *)&mAnimTime);
    }
    f32 full = 1.0f;
    EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)0x8000, ref->mId, 0, -1.0f, 0);
    UpdateTrackScale(track, mirrored);
    mESim->mAnimController.SetTrackIntensity(track, full, true);
    SetFXNodeArrayBlendFactor(track);
    if (param->GetBackwards() == 1) {
        mAnimFlags |= 0x200;
        mESim->mAnimController.SetTrackSpeed(track, -mPlayRate);
        mESim->mAnimController.SetTrackPos(track, full, true);
        mESim->mAnimController.GetMainTrack()->mFlags |= 0x8000000;
    } else {
        mAnimFlags &= ~0x200;
        mESim->mAnimController.SetTrackSpeed(track, mPlayRate);
    }
    mFXAnim = ref;
    *(int *)&mAnimTime = 0;
    UpdateAnimationValidityInline();
    return 1;
}

inline bool SAnimator2::ShouldEndSkillTrack()
{
    bool end = false;
    if (mESim->mAnimController.IsTrackAnimComplete((eTrackFlags)0x30)) {
        end = true;
    } else if ((mAnimFlags & 1) && (mESim->mAnimController.ExecutingFlags() & 0x20)) {
        if (mPerson->CountActions(false) > 0)
            end = true;
    }
    return end;
}

inline bool SAnimator2::isAnimationDone()
{
    bool done = mCurAnim != 0;
    if (done) {
        if (ShouldEndSkillTrack())
            mMainClip = 0;
        else
            done = false;
    }
    return done;
}

inline void SAnimator2::clearSuspendedCarry()
{
    if (mAnimFlags & 0x400) {
        mAnimFlags &= ~0x400;
        mESim->mAnimController.ResumeTrack((eTrackFlags)0x800);
        mESim->mAnimController.SetTrackBlendSmooth((eTrackFlags)0x800, 1.0f,
                                                   BlendingTweakTool::kDefaultBlendTime, 0.01f);
    }
}

// The primitive while no event waits: 2 as long as the clip runs, 1 at its end.
long SAnimator2::ProcessNoDequeueEvent(const AnimateNewParam *param, int, StackElem *elem)
{
    if (isAnimationDone()) {
        if (field_0x19c < 0) {
            int event;
            if (param->GetBackwards())
                event = -(field_0x19c + 1);
            else
                event = field_0x19c;
            if ((param->mFlags >> 5) & 1) {
                int local = param->mEventLocal;
                TREE_CHECK(mPerson, local < elem->mNumLocals, 8, return -1);
                elem->GetLocals()[local] = event;
            } else {
                TREE_CHECK(mPerson, elem->mNumParams > 0, 8, return -1);
                elem->GetParams()[0] = event;
            }
            field_0x19c++;
            UpdateAnimationValidityInline();
            return 0;
        }
        field_0x198 = 0;
        clearSuspendedCarry();
        mPerson->SetPersonData(3, 0);
        UpdateAnimationValidityInline();
        return 1;
    }
    UpdateAnimationValidityInline();
    return 2;
}

// The primitive's first call: finds and starts the clip. True when `result` is the primitive's.
int SAnimator2::ProcessAnimatePrimitiveNotEntered(long &result, const AnimateNewParam *param, const AnimRef *&ref,
                                                  StackElem *elem, bool overrideCarry, bool flipped)
{
    bool mirrored = false;
    if (!field_0x198) {
        int behavior = param->GetBehavior();
        long ready;
        if (behavior == 6) {
            ready = SelectAlgorithmicIdle(ref, mirrored);
        } else {
            ready = resolveSkillForPrimitive(elem, param, ref, mirrored);
            if (ready == 1)
                ready = loadSkillAnim(ref);
        }
        if (ready != 1) {
            result = ready;
            UpdateAnimationValidityInline();
            return 1;
        }
        f32 time = 0.0f;
        if (param->mSyncCombo) {
            ready = mPerson->SyncObjectIsReady((s8)param->mSyncCombo, &time);
            if (ready != 1) {
                result = ready;
                UpdateAnimationValidityInline();
                return 1;
            }
        }
        bool restart = true;
        if (mResume == 1 && mResumeClip == ref->mId)
            restart = false;
        stopCurAnim(restart);
        if (behavior == 6) {
            mAnimFlags &= ~0x200000;
            if (!startSkill(ref, param->GetBackwards(), 0x20, mirrored, time, flipped)) {
                result = 2;
                return 1;
            }
            selectIdleOverlay();
        } else {
            if (!startSkill(ref, param->GetBackwards(), 0x10, mirrored, time, flipped)) {
                result = 2;
                return 1;
            }
        }
        ProcessOverrideCarry(overrideCarry);
        field_0x198 = 1;
        if (restart)
            field_0x19c = 0;
    }
    return 0;
}

// Primitive 0x40, Idle: starts an idle clip, or lets the one that runs go on. 2 while a clip loads.
long SAnimator2::TryIdleAnimate(StackElem *elem, IdleAnimateParam *param)
{
    int anim = param->mAnim;
    if (mPendingAnimID) {
        if (!_animman.GetRef(mPendingAnimID))
            return 2;
        _animman.DelRef(mPendingAnimID, 1);
        mPendingAnimID = 0;
        mNumPendingAnims--;
    }
    const AnimRef *ref;
    bool mirrored = false;
    long result;
    if (anim == 0 && !param->GetUsesStackVarForAnimID() && !param->GetUseAlgorithmicSelection()) {
        EACTrack *track = mESim->mAnimController.GetMainTrack();
        if (track)
            track->mFlags = (track->mFlags & 0xfffdff00) | 0x20020;
        mAnimFlags |= 0x200000;
        result = 1;
    } else {
        mAnimFlags &= ~0x200000;
        if (param->GetUseAlgorithmicSelection()) {
            if (!mESim->mAnimController.IsTrackAnimComplete((eTrackFlags)0x20000))
                return 1;
            result = SelectAlgorithmicIdle(ref, mirrored);
        } else {
            result = resolveSkillForPrimitive(elem, param, ref, mirrored);
            if (result == 1) {
                if (ref->mId == mESim->mAnimController.GetTrackAnimId((eTrackFlags)0x20000))
                    return 1;
                result = loadSkillAnim(ref);
            }
        }
        f32 time = 0.0f;
        if (param->GetSyncObject() > 0)
            result = mPerson->SyncObjectIsReady(param->GetSyncObject(), &time);
        if (result == 1) {
            bool restart = true;
            if (mResume == 1 && mResumeClip == ref->mId)
                restart = false;
            stopCurAnim(true);
            if (!startSkill(ref, param->GetBackwards(), 0x20, mirrored, time, false))
                return 2;
            if (param->GetBehavior() == 2 || param->GetBehavior() == 0) {
                EACTrack *track = mESim->mAnimController.GetMainTrack();
                if (track)
                    track->field_0x11 = 0;
            }
            if (restart)
                field_0x19c = 0;
        }
    }
    if (result == 1) {
        if (param->GetUseIdleOverlays() && IsIdlingInline(mPerson)) {
            mAnimFlags &= ~0x2000;
            selectIdleOverlay();
        } else {
            stopIdleOverlay();
            mAnimFlags |= 0x2000;
        }
    }
    return result;
}

// Starts a clip on a track, `time` seconds in (not for one that goes on from where it was, by
// mResume), and runs the events of what it skips.
bool SAnimator2::startSkill(const AnimRef *ref, bool backwards, u32 flags, bool scaled, f32 time, bool mirrored)
{
    if (!mESim->mAnimController.mTracks)
        return false;
    mAnimFlags |= 0x10000;
    ERAnim *anim;
    if (mResume == 1 && mResumeClip == ref->mId)
        anim = (ERAnim *)_animman.AddRef(ref->mId, 0, 0);
    else
        anim = (ERAnim *)_animman.GetRef(ref->mId);
    int length = 0;
    if (anim)
        length = anim->field_0x14;
    if (mCurAnim)
        MakeSureAllAnimEventsAreDone(mCurAnim, mEventFrame);
    mCurAnim = ref;
    bool fresh = true;
    f32 pos = 0.0f;
    if (mResume == 1 && mResumeClip == ref->mId) {
        if (length) {
            pos = (f32)mEventFrame / (f32)length;
            pos = pos >= 0.0f ? pos <? 1.0f : 0.0f;
            fresh = false;
        }
        _animman.DelRef(ref->mId, 1);
    } else {
        mEventFrame = 0;
        field_0x17c = 0.0f;
    }
    mResume = 0;
    mResumeClip = 0;
    mMainClip = ref->mId;
    EACTrack *track;
    if (mESim->mAnimController.ExecutingFlags() & 0x21)
        track = mESim->mAnimController.SetTrackAnim((eTrackFlags)flags, ref->mId, -1, BlendingTweakTool::kIdleToSkillBlendTime, 0);
    else
        track = mESim->mAnimController.SetTrackAnim((eTrackFlags)flags, ref->mId, -1, -1.0f, 0);
    if (mirrored)
        track->mFlags |= 0x20000000;
    UpdateTrackScale(track, scaled);
    if (fresh && track && track->mAnim) {
        f32 seconds = (f32)(int)track->mAnim->field_0x14 * 0.001f;
        pos = GetAnimControllerOutOfLine()->field_0x5c * time / seconds;
        pos = pos >= 0.0f ? pos <? 1.0f : 0.0f;
    }
    if (backwards == true) {
        mESim->mAnimController.SetTrackSpeed(track, -mPlayRate);
        mESim->mAnimController.SetTrackPos(track, 1.0f, true);
        mAnimFlags |= 0x100;
        mESim->mAnimController.GetMainTrack()->mFlags |= 0x8000000;
    } else {
        mESim->mAnimController.SetTrackSpeed(track, mPlayRate);
        mESim->mAnimController.SetTrackPos(track, pos, true);
        mAnimFlags &= ~0x100;
    }
    if (fresh && time != 0.0f) {
        int frame = (int)(GetAnimControllerOutOfLine()->field_0x5c * time * 1000.0f);
        processEvents(mCurAnim, 0, frame, ((int)mAnimFlags >> 8) & 1, false);
        mEventFrame = frame;
    }
    ClearLowMotivePendingAnimInline();
    mRealDir = getPersonDirectionInline();
    return true;
}

// Wii: ObjectSlot::GetObjectID, as in AdultSimAnimator.cpp.
static inline s16 GetSlotID(const ObjectSlot *slot)
{
    return slot->mObjectID;
}

// Lets the arm down, and lets the camera fade the object again (startCarry stopped that).
inline void SAnimator2::stopCarry()
{
    ObjectModule *module = GetObjectModule();
    if (field_0x210) {
        cXObject *object = module->GetObjectFromID(field_0x210);
        if (object && object->GetISimInstance())
            ((EIStaticModel *)object->GetISimInstance())->mInterestFade = 1;
        field_0x210 = 0;
    }
    if (mIdleFlags & 2) {
        const AnimRef *ref;
        bool mirrored;
        GetStdAnimRef(mPerson, (StdAnimIdx)0x26, ref, mirrored);
        if (!_animman.GetRef(ref->mId))
            _animman.DelRefAsync(ref->mId, 1);
        else
            _animman.EResourceManager::DelRef(ref->mId, 1);
        mIdleFlags &= ~2;
    } else {
        if (mAnimFlags & 0x400)
            mESim->mAnimController.SetTrackIntensity((eTrackFlags)0x800, 0.0f);
        else
            mESim->mAnimController.SetTrackBlendSmooth((eTrackFlags)0x800, 0.0f, BlendingTweakTool::kCarryBlendTime, 0.01f);
        clearSuspendedCarry();
        mAnimFlags &= ~0x800;
    }
}

// Holds the arm's clip while its track is silent, picks the clip for the object carried, by its
// type, and ends the carrying once the hands are empty.
void SAnimator2::updateCarryAnimation()
{
    if ((mAnimFlags & 0x400)
        && 0.0001f == mESim->mAnimController.GetTrackIntensity((eTrackFlags)0x800))
        mESim->mAnimController.SuspendTrack((eTrackFlags)0x800);
    if (mAnimFlags & 0x800) {
        if (mAnimFlags & 1) {
            if (!(mAnimFlags & 0x4000)) {
                if (mPerson->IsCarryingDCObject()) {
                    u32 id = 0;
                    s16 carried = GetSlotID(mPerson->GetObjectSlotOutOfLine(0));
                    cXObject *object = mPerson->GetObjectFromID(carried);
                    switch (object->GetDef()[5]) {
                    case 0x23:
                        id = 0xaf5d68a9;
                        break;
                    case 0x24:
                        id = 0xa3cdf677;
                        break;
                    case 0x25:
                        id = 0;
                        break;
                    }
                    if (id)
                        mESim->mAnimController.SetTrackAnim((eTrackFlags)0x800, id, 0, -1.0f, 0);
                    mAnimFlags |= 0x4000;
                }
            }
        }
        if (GetSlotID(mPerson->GetObjectSlotOutOfLine(0)) == 0)
            stopCarry();
    }
}

// Any of the low bits of person data 11 asks for the censor square. Only a Sim with a face has
// the 51 bones.
void SAnimator2::updateCensor()
{
    s16 censor = mPerson->GetPersonData(0xb);
    if (mESim->mAnimController.GetNodeCount() >= 0x33) {
        field_0x228 = 0;
        mESim->field_0x794 = 0;
        if (censor & 0x80)
            field_0x228 = 1;
        if (censor & 1)
            field_0x228 = 1;
        if (censor & 2)
            field_0x228 = 1;
        if (censor & 4)
            field_0x228 = 1;
        if (censor & 8)
            field_0x228 = 1;
        if (censor & 0x10)
            field_0x228 = 1;
        if (censor)
            ((EIStaticModel *)mESim)->mFrontPlaneFade = 2;
        else
            ((EIStaticModel *)mESim)->mFrontPlaneFade = 1;
    }
}
