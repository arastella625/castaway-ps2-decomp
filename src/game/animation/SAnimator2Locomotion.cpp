#include "game/animation/SAnimator2.h"

#include "base/core/EVec3Decomp.h"
#include "common/EGlobal.h"
#include "engine/manager/EAnimManager.h"
#include "game/animation/LowMotiveAnim.h"
#include "game/animation/SAnimator2Inlines.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core2/cXPerson.h"
extern "C" f32 cosf(f32 x);
extern "C" f32 sinf(f32 x);

// What picks the clips for walking: the gait, the low-motive walks, and loading and dropping them.

// The clip to play for a locomotion index: wading Sims have their own set.
StdAnimIdx SAnimator2::GetLocomotionAnimIndex(StdAnimIdx index)
{
    if (mLocomotionState == 0)
        return index;
    if (mLocomotionState == 1) {
        switch (index) {
        case 0xe:
            return (StdAnimIdx)0x4f;
        case 0x8:
        case 0x1d:
            return (StdAnimIdx)0x50;
        case 0x6:
        case 0x1f:
            return (StdAnimIdx)0x51;
        case 0x11:
        case 0x21:
            return (StdAnimIdx)0x52;
        case 0x4:
        case 0x23:
            return (StdAnimIdx)0x53;
        case 0x31:
            return (StdAnimIdx)0x57;
        case 0x32:
            return (StdAnimIdx)0x57;
        case 0x12:
        case 0x14:
        case 0x3b:
            return (StdAnimIdx)0x55;
        case 0x15:
            return (StdAnimIdx)0x56;
        case 0x46:
            return (StdAnimIdx)0x54;
        default:
            return (StdAnimIdx)0x54;
        }
    }
    return index;
}

void SAnimator2::UpdateTrackScale(EACTrack *track, bool scaled)
{
    if (scaled)
        mESim->mAnimController.SetTrackScale(track, MiscTweakTool::kTrackScale);
}

void SAnimator2::getWalkRunSkillID(const AnimRef *&ref, bool &scaled)
{
    getWalkRunSkillIDInline(ref, scaled);
}

// A Sim on auto-run whose walk isn't a low-motive one runs outdoors (room 0) and walks indoors.
// True when the style changed.
inline bool SAnimator2::UpdateNPCAutoRunState()
{
    bool changed = false;
    if (mAutoRun && !mLowMotive) {
        if (mPerson->mCurrentRoom == 0) {
            if (mWalkRunStyle != 1 && mWalkRunStyle != 2) {
                mWalkRunStyle = 1;
                changed = true;
            }
        } else if (mWalkRunStyle != 0) {
            mWalkRunStyle = 0;
            changed = true;
        }
    }
    return changed;
}

// Swaps the main track's clip when the auto-run state changes the gait. The new clip starts at
// the old one's position, so the feet keep their phase.
void SAnimator2::UpdateNPCAutoRun()
{
    if (UpdateNPCAutoRunState() == true) {
        setMovementVelocityFromAnimation();
        const AnimRef *ref;
        bool scaled;
        getWalkRunSkillIDInline(ref, scaled);
        f32 pos = mESim->mAnimController.GetTrackPos((eTrackFlags)0x20000);
        UpdateTrackScale(mESim->mAnimController.SetTrackAnim((eTrackFlags)2, ref->mId, 2,
                                                             BlendingTweakTool::kWalkRunBlendTime, 0),
                         scaled);
        mESim->mAnimController.SetTrackPos((eTrackFlags)0x20000, pos, true);
        SetSkillName(ref);
    }
}

// Only a wading Sim's facing is set here (the boar and chimp set theirs always).
void SAnimator2::UpdateSimDirection(f32 direction)
{
    if (mLocomotionState == 1) {
        mRealDir = direction;
        while (mRealDir > 3.14159265f)
            mRealDir -= 6.2831853f;
        while (mRealDir <= -3.14159265f)
            mRealDir += 6.2831853f;
    }
}

int SAnimator2::shouldUseLowMotiveWalk()
{
    return shouldUseLowMotiveWalkInline();
}

// The low-motive walk's clip for a route (Wii: SM), dropping the one for direct control (DC).
void SAnimator2::LoadSMOptionalMotionAnims()
{
    const AnimRef *ref;
    bool mirrored = false;
    if (mAnimFlags & 0x400000)
        UnloadDCOptionalMotionAnims();
    if (!(mAnimFlags & 0x2000000)) {
        mLowMotive = shouldUseLowMotiveWalk();
        if (mLowMotive) {
            mAnimFlags |= 0x2000000;
            if (mLowMotive == 5) {
                GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x12), ref, mirrored);
                _animman.AddRefAsync(ref->mId);
            } else if (mLowMotive == 9) {
                GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x3b), ref, mirrored);
                _animman.AddRefAsync(ref->mId);
            }
        }
    }
}

inline void SAnimator2::LoadDCOptionalMotionAnimsInline()
{
    const AnimRef *ref;
    bool mirrored = false;
    if (mAnimFlags & 0x2000000)
        UnloadSMOptionalMotionAnims();
    if (!(mAnimFlags & 0x400000)) {
        mLowMotive = shouldUseLowMotiveWalk();
        if (mLowMotive) {
            mAnimFlags |= 0x400000;
            if (mLowMotive == 5) {
                GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x12), ref, mirrored);
                _animman.AddRefAsync(ref->mId);
            } else if (mLowMotive == 9) {
                GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x3b), ref, mirrored);
                _animman.AddRefAsync(ref->mId);
            }
        }
    }
}

void SAnimator2::LoadDCOptionalMotionAnims()
{
    LoadDCOptionalMotionAnimsInline();
}

void SAnimator2::UnloadDCOptionalMotionAnims()
{
    const AnimRef *ref;
    bool mirrored = false;
    if (mAnimFlags & 0x400000) {
        mAnimFlags &= ~0x400000;
        if (mLowMotive == 5) {
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x12), ref, mirrored);
            if (_animman.GetRef(ref->mId))
                _animman.DelRef(ref->mId, 1);
            else
                _animman.DelRefAsync(ref->mId, 1);
        } else if (mLowMotive == 9) {
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x3b), ref, mirrored);
            if (_animman.GetRef(ref->mId))
                _animman.DelRef(ref->mId, 1);
            else
                _animman.DelRefAsync(ref->mId, 1);
        }
        mLowMotive = 0;
    }
}

void SAnimator2::UnloadSMOptionalMotionAnims()
{
    const AnimRef *ref;
    bool mirrored = false;
    if (mAnimFlags & 0x2000000) {
        mAnimFlags &= ~0x2000000;
        if (mLowMotive == 5) {
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x12), ref, mirrored);
            if (_animman.GetRef(ref->mId))
                _animman.DelRef(ref->mId, 1);
            else
                _animman.DelRefAsync(ref->mId, 1);
        } else if (mLowMotive == 9) {
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x3b), ref, mirrored);
            if (_animman.GetRef(ref->mId))
                _animman.DelRef(ref->mId, 1);
            else
                _animman.DelRefAsync(ref->mId, 1);
        }
        mLowMotive = 0;
    }
}

// States 12 to 14 are the direct-control ones.
void SAnimator2::CheckOptionalMotionAnimStatusOnStateChange(eAnimState state)
{
    if (state >= 12 && state < 15)
        LoadDCOptionalMotionAnimsInline();
    else
        UnloadDCOptionalMotionAnims();
    if ((mAnimState == 9 || mAnimState == 0) && state != 9)
        UnloadOptionalIdleAnim();
}

void SAnimator2::SetNextStateFromCompletedTurn()
{
    mTurnStartDir = mRealDir;
    if (mDesiredAnimState == 12 || mDesiredAnimState == 9) {
        UnloadDCOptionalMotionAnims();
        mAnimState = 9;
    } else if (mDesiredAnimState == 14 && (mPerson->IsCarryingDCObject() || shouldUseLowMotiveWalk())) {
        LoadDCOptionalMotionAnims();
        mAnimState = 13;
    } else if (mAnimState != mDesiredAnimState) {
        CheckOptionalMotionAnimStatusOnStateChange((eAnimState)mDesiredAnimState);
        mAnimState = mDesiredAnimState;
    }
}

void SAnimator2::ClearLowMotivePendingAnim()
{
    ClearLowMotivePendingAnimInline();
}

void SAnimator2::SetPendingLowMotiveAnim(const AnimRef *&ref)
{
    SetPendingLowMotiveAnimInline(ref);
}

void SAnimator2::clearImpatientIdleAnimation()
{
    if (mAnimFlags & 0x40000) {
        const AnimRef *ref;
        bool mirrored = false;
        mAnimFlags &= ~0x40000;
        GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x41), ref, mirrored);
        if (_animman.GetRef(ref->mId))
            _animman.DelRef(ref->mId, 1);
        else
            _animman.DelRefAsync(ref->mId, 1);
    }
}

inline void SAnimator2::UnloadPendingLongIdleAnimInline()
{
    const AnimRef *ref;
    bool mirrored = false;
    int index = -1;
    field_0x1c8 = 0;
    if (mAnimFlags & 0x80000) {
        if (mLongIdle)
            index = mLongIdle;
        if (index != -1) {
            GetStdAnimRef(mPerson, (StdAnimIdx)index, ref, mirrored);
            if (_animman.GetRef(ref->mId))
                _animman.DelRef(ref->mId, 1);
            else
                _animman.DelRefAsync(ref->mId, 1);
            mLongIdle = 0;
            mAnimFlags &= ~0x80000;
        }
    } else {
        mLongIdle = 0;
    }
}

void SAnimator2::UnloadPendingLongIdleAnim()
{
    UnloadPendingLongIdleAnimInline();
}

inline void SAnimator2::stopIdleOverlayInline()
{
    if (mIdleFlags & 1) {
        const AnimRef *ref;
        bool mirrored;
        GetStdAnimRef(mPerson, (StdAnimIdx)mIdleOverlay, ref, mirrored);
        if (!_animman.GetRef(ref->mId))
            _animman.DelRefAsync(ref->mId, 1);
        else
            _animman.DelRef(ref->mId, 1);
        mIdleFlags &= ~1;
        mIdleOverlay = 0;
        mAnimFlags &= ~0x1000;
    } else if (mAnimFlags & 0x1000) {
        mAnimFlags &= ~0x1000;
        mESim->mAnimController.SetTrackBlendSmooth((eTrackFlags)0x100, 0.0f,
                                                   BlendingTweakTool::kExitIdleOverlayBlend, 0.01f);
    }
}

void SAnimator2::stopIdleOverlay()
{
    stopIdleOverlayInline();
}

// The Sim has turned to what it is aware of.
void SAnimator2::setAwarenessFollowMiddle()
{
    mFollowStage = 7;
    stopIdleOverlayInline();
    mAnimFlags &= ~0x5e;
}

// While the Sim idles: ends an overlay that has played, and starts the low-motive idle once its
// clip has loaded.
void SAnimator2::handleSkillIdleAnimation()
{
    mESim->DrawSim(true);
    const AnimRef *ref;
    bool mirrored = false;
    if (mIdleFlags & 1)
        selectIdleOverlay();
    if ((mAnimFlags & 0x1000) && mESim->mAnimController.IsTrackAnimComplete((eTrackFlags)0x100))
        stopIdleOverlayInline();
    else
        selectIdleOverlay();
    if (mAnimFlags & 0x200000)
        return;
    if (mAnimFlags & 0x100000) {
        StdAnimIdx index;
        switch (mIdleMotive) {
        case 5:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3c);
            break;
        case 9:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3a);
            break;
        case 7:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3e);
            break;
        case 8:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3f);
            break;
        case 14:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x40);
            break;
        case 15:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3d);
            break;
        default:
            index = GetLocomotionAnimIndex((StdAnimIdx)3);
            break;
        }
        GetStdAnimRef(mPerson, index, ref, mirrored);
        SetPendingLowMotiveAnim(ref);
        if (_animman.GetRef(ref->mId)) {
            mAnimFlags |= 0x8000000;
            EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)0x20, ref->mId, -1, -1.0f, 0);
            UpdateTrackScale(track, mirrored);
            SetSkillName(ref);
            SetIdleAnimPlaybackParameters(track);
            ClearLowMotivePendingAnimInline();
        }
    }
}

// Standing about: picks the next idle when the last one ends, the low-motive idle when one is
// due, and the impatient one when a Sim has waited kImpatientWaitTime for the player.
void SAnimator2::handleIdleAnimation()
{
    bool mirrored = false;
    int idle = mPerson->GetIdleState();
    mESim->DrawSim(true);
    mAnimFlags &= ~0x2000;
    if (!mIdleInitialized || mIdleState != idle)
        SetIdleInitialized(true);
    if (mIdleFlags & 1)
        selectIdleOverlay();
    else if ((mAnimFlags & 0x1000) && mESim->mAnimController.IsTrackAnimComplete((eTrackFlags)0x100))
        stopIdleOverlayInline();
    mIdleState = mPerson->GetIdleState();
    bool complete = mESim->mAnimController.IsTrackAnimComplete((eTrackFlags)0x21);
    bool impatient = false;
    if (mIdleState == 3) {
        field_0x1d4 += _dt;
        if (field_0x1d4 > MiscTweakTool::kImpatientWaitTime &&
            field_0x1d4 - _dt <= MiscTweakTool::kImpatientWaitTime) {
            impatient = true;
            stopIdleOverlayInline();
        }
    }
    if (mAnimFlags & 0x100000) {
        const AnimRef *ref;
        StdAnimIdx index;
        switch (mIdleMotive) {
        case 5:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3c);
            break;
        case 9:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3a);
            break;
        case 7:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3e);
            break;
        case 8:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3f);
            break;
        case 14:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x40);
            break;
        case 15:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3d);
            break;
        default:
            index = GetLocomotionAnimIndex((StdAnimIdx)3);
            break;
        }
        GetStdAnimRef(mPerson, index, ref, mirrored);
        SetPendingLowMotiveAnimInline(ref);
        if (_animman.GetRef(ref->mId)) {
            mAnimFlags |= 0x8000000;
            SetSkillName(ref);
            EACTrack *track;
            if (mESim->mAnimController.ExecutingFlags() & 0xc) {
                EACTrack *old;
                track = mESim->mAnimController.SetTrackAnim((eTrackFlags)1, ref->mId, -1,
                                                            BlendingTweakTool::kTurnToIdleBlendTime, &old);
                UpdateTrackScale(track, mirrored);
                if (mMonitoredTrack)
                    DetachMonitoredTrackInline();
                mMonitoredTrack = old;
            } else {
                track = mESim->mAnimController.SetTrackAnim((eTrackFlags)1, ref->mId, -1, -1.0f, 0);
                UpdateTrackScale(track, mirrored);
            }
            SetIdleAnimPlaybackParameters(track);
            ClearLowMotivePendingAnimInline();
        }
    } else if (complete || impatient) {
        int index = -1;
        switch (mIdleState) {
        case -1:
            break;
        case 0:
            index = selectRandomIdle();
            selectIdleOverlay();
            field_0x1d4 = 0.0f;
            break;
        case 1:
            index = 1;
            field_0x1d4 = 0.0f;
            break;
        case 2:
            index = 2;
            field_0x1d4 = 0.0f;
            break;
        case 3:
            if (field_0x1d4 > MiscTweakTool::kImpatientWaitTime) {
                index = 0x42;
            } else if (complete) {
                index = selectRandomIdle();
                selectIdleOverlay();
            }
            break;
        case 4:
            index = 0x4d;
            field_0x1d4 = 0.0f;
            break;
        }
        if (index == -1)
            return;
        if (mIdleMotive) {
            LoadOptionalIdleAnim(mirrored);
            if ((mAnimFlags & 0x100000) && !_animman.GetRef(mPendingLowMotiveAnim))
                return;
        }
        const AnimRef *ref;
        GetStdAnimRef(mPerson, (StdAnimIdx)index, ref, mirrored);
        SetSkillName(ref);
        EACTrack *track;
        if (mESim->mAnimController.ExecutingFlags() & 0xc) {
            EACTrack *old;
            track = mESim->mAnimController.SetTrackAnim((eTrackFlags)1, ref->mId, -1,
                                                        BlendingTweakTool::kTurnToIdleBlendTime, &old);
            UpdateTrackScale(track, mirrored);
            if (mMonitoredTrack)
                DetachMonitoredTrackInline();
            mMonitoredTrack = old;
        } else {
            track = mESim->mAnimController.SetTrackAnim((eTrackFlags)1, ref->mId, -1, -1.0f, 0);
            UpdateTrackScale(track, mirrored);
        }
        SetIdleAnimPlaybackParameters(track);
        if (mAnimFlags & 0x100000) {
            if (mPendingLowMotiveAnim == ref->mId)
                mAnimFlags |= 0x8000000;
            ClearLowMotivePendingAnimInline();
        }
    }
}

// Entering or leaving the water swaps the clips, so the optional ones are dropped.
void SAnimator2::UpdateLocomotionState(eLocomotionState state)
{
    if (mLocomotionState != state) {
        UnloadDCOptionalMotionAnims();
        UnloadOptionalIdleAnim();
        UnloadPendingLongIdleAnimInline();
        mLocomotionState = state;
        if (mESim->mAnimController.ExecutingFlags() & 2)
            mAnimFlags &= ~2;
    }
}

void SAnimator2::updateMovementState()
{
    eLocomotionState state = (eLocomotionState)GetCurrentLocomotionState();
    UpdateLocomotionState(state);
    if (mFollowStage >= 6) {
        awarenessMove();
    } else if (mFollowMode == 1) {
        if (mRoute->size() == 0) {
            mRoute->clear();
            mFollowMode = 0;
            mFollowStage = 0;
            mCurDestNode = 0;
        } else if (mAnimState != 0x12) {
            moveAnimation();
        }
    } else if (mAnimFlags & 1) {
        updateFreeMoveState();
    }
}

void SAnimator2::setFirstFollowMode(eFollowMode mode)
{
    mFollowMode = 1;
    if (mFollowStage < 6) {
        mFollowStage = mode;
        mAnimFlags &= ~0x7e;
        mESim->mAnimController.BlendAllOutgoingTracks(0.0f, 0.1f, true);
        mMonitoredTrack = 0;
    }
}

// How fast the Sim turns, in radians a second.
f32 SAnimator2::GetTurnRate()
{
    f32 rate = 6.2831853f;
    if (mFollowStage == 3 || mPortalState == 2) {
        if (IsSmoothRouteEnabled())
            return mSmoothTurnRate;
        return rate;
    }
    if (mAnimState == 12) {
        rate = DirectControlTweakTool::kTurnRateInPlace;
    } else if (mAnimState == 13 || mAnimState == 14) {
        rate = DirectControlTweakTool::kTurnRateMoving;
    } else if (mPerson->IsPet()) {
        rate = 3.7699115f;
        if (!IsSmoothRouteEnabled() && mFollowStage == 1)
            rate = 11.309734f;
    } else if (mPerson->IsChimp()) {
        rate = 3.0159292f;
    } else if (mPerson->IsBoar()) {
        rate = 3.7699115f;
    } else {
        rate = 6.9115043f;
    }
    return rate;
}

// The impatient idle: started once its clip is loaded, asked for until then. A low motive's
// pending clip is dropped for it.
void SAnimator2::handleImpatientIdleAnimation()
{
    if (mAnimFlags & 0x1000000)
        return;
    const AnimRef *ref;
    bool scaled = false;
    GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x41), ref, scaled);
    if (!ref)
        return;
    if (_animman.GetRef(ref->mId)) {
        if (mAnimFlags & 0x40000)
            _animman.DelRef(ref->mId, 1);
        EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)1, ref->mId, -1,
                                                              BlendingTweakTool::kDefaultBlendTime, 0);
        UpdateTrackScale(track, scaled);
        mAnimFlags |= 0x1000000;
        mAnimFlags &= ~0x40000;
        mESim->mAnimController.SetTrackPos(track, 0.0f, true);
    } else if (!(mAnimFlags & 0x40000)) {
        _animman.AddRefAsync(ref->mId);
        mAnimFlags |= 0x40000;
    }
    ClearLowMotivePendingAnimInline();
}

// The clip for a turn on the spot, by its size (1 to 5) and its side: a negative one is the same
// clip with `flipped` set. In follow stages 1 and 8, or under direct control, the set is another
// one, whose two smallest turns share a clip.
inline void SAnimator2::getTurnSkillIDInline(const AnimRef *&ref, int turn, bool &flipped, bool &mirrored)
{
    flipped = false;
    mirrored = false;
    if (mFollowStage == 1 || mFollowStage == 8 || IsDirectControlEnabled()) {
        switch (turn) {
        case -1:
        case -2:
            flipped = true;
        case 1:
        case 2:
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x1d), ref, mirrored);
            break;
        case -3:
            flipped = true;
        case 3:
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x1f), ref, mirrored);
            break;
        case -4:
            flipped = true;
        case 4:
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x21), ref, mirrored);
            break;
        case -5:
            flipped = true;
        case 5:
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x23), ref, mirrored);
            break;
        }
    } else {
        switch (turn) {
        case -1:
            flipped = true;
        case 1:
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0xe), ref, mirrored);
            break;
        case -2:
            flipped = true;
        case 2:
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x8), ref, mirrored);
            break;
        case -3:
            flipped = true;
        case 3:
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x6), ref, mirrored);
            break;
        case -4:
            flipped = true;
        case 4:
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x11), ref, mirrored);
            break;
        case -5:
            flipped = true;
        case 5:
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x4), ref, mirrored);
            break;
        }
    }
}

void SAnimator2::getTurnSkillID(const AnimRef *&ref, int turn, bool &flipped, bool &mirrored)
{
    getTurnSkillIDInline(ref, turn, flipped, mirrored);
}

#ifdef NON_MATCHING
// Which half of the run cycle the main track is in.
inline bool SAnimator2::getIsLeftFootUp()
{
    f32 pos = mESim->mAnimController.GetTrackPos((eTrackFlags)0x20000);
    bool left = true;
    if (pos >= 0.25f && pos < 0.75f)
        left = false;
    return left;
}

// Wii: SetSkillName, then the start of the track.
inline EACTrack *SAnimator2::StartSkill(const AnimRef *ref, u8 once)
{
    u32 flags = mAnimFlags | 0x10000;
    f32 blend = BlendingTweakTool::kDefaultBlendTime;
    mCurAnim = ref;
    mEventFrame = 0;
    mAnimFlags = flags;
    field_0x17c = 0.0f;
    EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)1, ref->mId, -1, blend, 0);
    track->field_0x11 = once;
    return track;
}

// Starts the clip that stops a run, the one for the foot that is up. Bit 23 of mAnimFlags keeps
// it from starting twice.
// 5 of 103 words differ, all in SetSkillName's stores: the game sets the flag before it loads the
// blend time, and stores the event frame before the flags. Tried: the inline, the four stores in
// every order, and the blend time and the flags as locals before and after them (34 spellings).
void SAnimator2::handleRunStopAnimation()
{
    if (mAnimFlags & 0x800000)
        return;
    const AnimRef *ref;
    bool scaled;
    bool left = getIsLeftFootUp();
    if (mLocomotionState == 1)
        GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x54), ref, scaled);
    else if (left)
        GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x31), ref, scaled);
    else
        GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x32), ref, scaled);
    EACTrack *track = StartSkill(ref, 1);
    mESim->mAnimController.SetTrackPos(track, 0.0f, true);
    mESim->mAnimController.SetTrackSpeed(track, mPlayRate * mPauseMultiplier);
    UpdateTrackScale(track, scaled);
    mAnimFlags |= 0x800000;
}
#endif

// The game calls it out of line here; SoundPlayer.h has the inline body.
void QuietBySourceIDOutOfLine(cSoundPlayer *player, int source) __asm__("QuietBySourceID__12cSoundPlayeri"); // 0x24A360

// Wii: EAnimController::GetFirstOutgoingTrack, inlined on PS2.
static inline EACTrack *GetFirstOutgoingTrack(EAnimController &controller)
{
    int index = controller.field_0x78[0];
    return index != -1 ? &controller.mTracks[index] : 0;
}

// The states of a Sim that the player steers: turning on the spot, or on to the state asked for.
// State 9 stands, 0xa is impatient, 0xb ends a walk, 0xc turns, 0xd and 0xe walk.
void SAnimator2::updateFreeMoveState()
{
    f32 time = _dt * mPlayRate * mPauseMultiplier;
    if (field_0x160 != -10000.0f) {
        f32 delta = getDeltaDirFromDesiredDir(field_0x160);
        if (delta != 0.0f) {
            if (field_0x678 == -10000.0f)
                field_0x678 = mRealDir;
            if (mAnimState == 9 || mAnimState == 0xb) {
                if (mAnimState == 9)
                    QuietBySourceIDOutOfLine(GetSoundPlayer(), mPerson->GetID());
                initShuffleRotation(delta);
                LoadDCOptionalMotionAnims();
                UnloadOptionalIdleAnim();
                UnloadPendingLongIdleAnim();
                mAnimState = 0xc;
                if (mLocomotionState == 1)
                    mTurnStartDir = mRealDir;
            }
            if (rotateAnimation(time, field_0x160, delta)) {
                field_0x160 = -10000.0f;
                field_0x678 = -10000.0f;
                SetNextStateFromCompletedTurn();
            }
        } else {
            SetNextStateFromCompletedTurn();
        }
        setPersonDirection(mRealDir);
        return;
    }
    if (mAnimState == 0xa) {
        if (mDesiredAnimState == 0xa) {
            if ((mAnimFlags & 0x1000000) && mESim->mAnimController.IsTrackAnimComplete((eTrackFlags)1)) {
                mAnimFlags &= ~0x1000000;
                mDesiredAnimState = 9;
                mAnimState = 9;
                UnloadDCOptionalMotionAnims();
                UnloadOptionalIdleAnim();
                UnloadPendingLongIdleAnim();
                mPerson->SetIdlePlayerSimAutonomous();
            }
            return;
        }
        mAnimFlags &= ~0x1000000;
        clearImpatientIdleAnimation();
    }
    EACTrack *outgoing = GetFirstOutgoingTrack(mESim->mAnimController);
    bool stopping = false;
    if (outgoing && (outgoing->mFlags & 2))
        stopping = true;
    if (mDesiredAnimState == 9 && (mAnimState == 0xe || (mAnimState == 0xd && stopping))) {
        mAnimState = 0xb;
        mAnimFlags &= ~0x800000;
        UnloadDCOptionalMotionAnims();
    } else if (mDesiredAnimState == 9 && mAnimState == 0xb) {
        if (mESim->mAnimController.IsTrackAnimComplete((eTrackFlags)1)) {
            mAnimState = 9;
            mAnimFlags &= ~0x800000;
            UnloadDCOptionalMotionAnims();
        }
    } else if (mDesiredAnimState == 0xe && (mPerson->IsCarryingDCObject() || shouldUseLowMotiveWalk())) {
        LoadDCOptionalMotionAnims();
        mAnimState = 0xd;
    } else if (mDesiredAnimState != mAnimState) {
        CheckOptionalMotionAnimStatusOnStateChange((eAnimState)mDesiredAnimState);
        mAnimState = mDesiredAnimState;
    }
}

// Wii: the four helpers of handleSidestepAnimation.
inline void SAnimator2::setSideStepSpeedFromAnimation(const AnimRef *ref)
{
    EVec3 trans;
    EACTrack track;
    if (!(mMeasuredClips & 0x10)) {
        ERAnim *anim = (ERAnim *)_animman.AddRef(ref->mId, 0, 0);
        if (anim) {
            f32 duration = getAnimDuration(anim) * (DirectControlTweakTool::kSidestepStopMotionTrackPos - DirectControlTweakTool::kSidestepStartMotionTrackPos);
            duration *= 0.5f;
            if (0.0f != duration) {
                track.mAnim = anim;
                mESim->mAnimController.CreateStreams(&track);
                EACTrackNodeStreams *streams = track.mStreams;
                int index = anim->mNodes[1].field_0xc;
                streams++;
                if (index != 0) {
                    if (index > 0)
                        trans = *(EVec3 *)&anim->field_0x50[index];
                    else
                        trans = streams->field_0x8->GetFrame((anim->field_0x18 - 1) * 0.5f);
                    f32 distance = CallFabsf(trans.y);
                    if (distance > kMinWalkAnimDistance) {
                        distance *= 16.0f;
                        mClipVelocity[4] = distance / duration;
                    }
                }
                mESim->mAnimController.DestroyStreams(&track);
                track.mAnim = 0;
            } else {
                _animman.DelRef(anim, 1);
            }
            mMeasuredClips |= 0x10;
        }
    }
}

inline void SAnimator2::getSidestepSkillIDs(const AnimRef *&ref, const AnimRef *&side, f32 angle, bool &mirrored, bool &sideMirrored)
{
    bool front = 1;
    bool left = 1;
    mirrored = false;
    sideMirrored = false;
    if (angle < -1.5707964f || angle > 1.5707964f)
        front = 0;
    if (angle > 0.0f)
        left = 0;
    if (left == 1) {
        GetStdAnimRef(mPerson, (StdAnimIdx)0x28, side, sideMirrored);
        if (front == 1)
            GetStdAnimRef(mPerson, (StdAnimIdx)0x2a, ref, mirrored);
        else
            GetStdAnimRef(mPerson, (StdAnimIdx)0x2c, ref, mirrored);
    } else {
        GetStdAnimRef(mPerson, (StdAnimIdx)0x27, side, sideMirrored);
        if (front == 1)
            GetStdAnimRef(mPerson, (StdAnimIdx)0x29, ref, mirrored);
        else
            GetStdAnimRef(mPerson, (StdAnimIdx)0x2b, ref, mirrored);
    }
}

inline f32 SAnimator2::getSidestepIntensity()
{
    f32 intensity = sinf(mSpeedRatio);
    intensity *= intensity;
    if (intensity < 0.0001f)
        intensity = 0.0f;
    else if (intensity > 0.9999f)
        intensity = 1.0f;
    return intensity;
}

inline void SAnimator2::initSidestep()
{
    const AnimRef *ref;
    const AnimRef *side;
    bool mirrored;
    bool sideMirrored;
    if (mMonitoredTrack)
        DetachMonitoredTrackInline();
    getSidestepSkillIDs(ref, side, mSpeedRatio, mirrored, sideMirrored);
    setSideStepSpeedFromAnimation(ref);
    f32 intensity = getSidestepIntensity();
    EACTrack *track;
    if (1.0f == intensity) {
        track = mESim->mAnimController.SetTrackAnim((eTrackFlags)0x40, side->mId, 2, BlendingTweakTool::kSidestepBlendTime, 0);
        track->field_0x11 = 0;
        UpdateTrackScale(track, sideMirrored);
    } else {
        mMonitoredTrack = mESim->mAnimController.SetTrackAnim((eTrackFlags)0x40, side->mId, 2, BlendingTweakTool::kSidestepBlendTime, 0);
        UpdateTrackScale(mMonitoredTrack, sideMirrored);
        mMonitoredTrack->mFlags &= ~0x40000;
        mMonitoredTrack->field_0x11 = 0;
        track = mESim->mAnimController.SetTrackAnim((eTrackFlags)2, ref->mId, 5, -1.0f, 0);
        track->field_0x11 = 0;
        UpdateTrackScale(track, mirrored);
        mESim->mAnimController.SetTrackPhaseLock(mMonitoredTrack, track, 0.0f);
        mESim->mAnimController.SetTrackIntensity(mMonitoredTrack, intensity, false);
    }
    mESim->mAnimController.SetTrackSpeed((eTrackFlags)0x20000, mPlayRate * DirectControlTweakTool::kRoutingSidestepVelocity / mClipVelocity[4]);
    mAnimFlags |= 2;
}

void SAnimator2::handleSidestepAnimation()
{
    if (mFollowStage == 2) {
        if (!(mAnimFlags & 2))
            initSidestep();
    }
}

// Walking and running under direct control: the clip, its speed, and one step of the Sim.
void SAnimator2::handleFreeMoveWalkRunAnimation()
{
    EVec3 oldPos;
    EVec2 facing;
    u32 id = mESim->mAnimController.GetTrackAnimId((eTrackFlags)0x20000);
    const AnimRef *ref;
    bool scaled;
    f32 time = _dt * mPlayRate * mPauseMultiplier;
    int style = 9;
    if (mAnimState == 13) {
        style = 8;
    } else if (mAnimState == 14 && mLowMotive) {
        ref = 0;
        if (mLowMotive == 5)
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x12), ref, scaled);
        else if (mLowMotive == 9)
            GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x3b), ref, scaled);
        if (ref && _animman.GetRef(ref->mId))
            style = 8;
    }
    if (style != mWalkRunStyle) {
        mOldWalkRunStyle = mWalkRunStyle;
        mWalkRunStyle = style;
    }
    oldPos = mPos;
    stopIdleOverlay();
    getWalkRunSkillIDInline(ref, scaled);
    if (ref->mId != id) {
        if (mMonitoredTrack && !(mMonitoredTrack->mFlags & 0x4000000))
            DetachMonitoredTrackInline();
        setMovementVelocityFromAnimation();
        EACTrack *old = 0;
        EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)2, ref->mId, 2, BlendingTweakTool::kWalkRunBlendTime, &old);
        UpdateTrackScale(track, scaled);
        SetSkillName(ref);
        if (old && (old->mFlags & 0x20000000))
            track->mFlags |= 0x20000000;
    }
    f32 speed = GetMovementVelocityFromStyle((eWalkRunStyle)mWalkRunStyle);
    speed += speed * field_0x164 * DirectControlTweakTool::kCameraZoomVelocityFactor;
    speed *= GetTrackScaleVelocityFactor();
    if (mWalkRunStyle == 8)
        mESim->mAnimController.SetTrackSpeed((eTrackFlags)0x20000, mPlayRate * speed / mClipVelocity[0]);
    else if (mWalkRunStyle == 9)
        mESim->mAnimController.SetTrackSpeed((eTrackFlags)0x20000, mPlayRate * speed / mClipVelocity[1]);
    mSpeedRatio = 0.0f;
    EACTrack *outgoing = GetFirstOutgoingTrack(mESim->mAnimController);
    if (outgoing) {
        mSpeedRatio = 1.0f - outgoing->mIntensity;
        f32 oldSpeed = 0.0f;
        if (outgoing->mFlags & 2) {
            oldSpeed = GetMovementVelocityFromStyle((eWalkRunStyle)mOldWalkRunStyle);
            oldSpeed += oldSpeed * field_0x164 * DirectControlTweakTool::kCameraZoomVelocityFactor;
            oldSpeed *= GetTrackScaleVelocityFactor();
        }
        speed = oldSpeed + (speed - oldSpeed) * mSpeedRatio;
    }
    facing.x = cosf(-mRealDir);
    facing.y = sinf(-mRealDir);
    EVec2 move(0.0f, 0.0f);
    move = facing * time * speed;
    mPos.x += move.x;
    mPos.y += move.y;
    mPerson->field_0x120 = 1;
    CheckCollision(*(EVec2 *)&oldPos, *(EVec2 *)&mPos);
    FTilePt tile;
    tile.mX = (int)(mPos.x + 0.5f);
    tile.mY = (int)(mPos.y + 0.5f);
    if (!mPerson->CanPlace(tile, mPerson->GetLevelOutOfLine(), 0, 0))
        mPos = oldPos;
    else
        mPerson->Place(tile, mPerson->GetLevelOutOfLine(), 0, 0);
    mPerson->field_0x120 = 0;
}

inline void SAnimator2::getMotionCurveSkillID(const AnimRef *&ref, bool &scaled)
{
    if (mWalkRunStyle == 0)
        GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x4b), ref, scaled);
    else if (mWalkRunStyle == 1)
        GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)0x4c), ref, scaled);
    else
        ref = 0;
}

inline void SAnimator2::SetupWalkRunCurveBlendTrack(EACTrack *track)
{
    f32 pos = mESim->mAnimController.GetTrackPos(mMonitoredTrack);
    if (pos > 0.0f)
        mESim->mAnimController.SetTrackPos(track, pos, false);
}

inline void SAnimator2::initWalkRun()
{
    const AnimRef *ref;
    bool scaled;
    const AnimRef *curve;
    bool curveScaled;
    EACTrack *old = 0;
    if (!((mAnimFlags & 1) || (mAnimFlags & 0x40000000)))
        UpdateNPCAutoRunState();
    if (IsSmoothRouteEnabled() && mCurDestNode <= mMinMovementIndex + 1 && !(mAnimFlags & 0x40000000))
        mWalkRunStyle = 0;
    getWalkRunSkillIDInline(ref, scaled);
    getMotionCurveSkillID(curve, curveScaled);
    EACTrack *curveTrack = 0;
    EACTrack *track;
    if (!IsSmoothRouteEnabled()) {
        f32 blend = -1.0f;
        if (mPerson->IsPet() || mPerson->IsChimp() || mPerson->IsBoar())
            blend = 0.0f;
        track = mESim->mAnimController.SetTrackAnim((eTrackFlags)2, ref->mId, 2, blend, &old);
    } else {
        if (curve) {
            curveTrack = mESim->mAnimController.SetTrackAnim((eTrackFlags)0x10000, curve->mId, 2, BlendingTweakTool::kDefaultBlendTime, 0);
            curveTrack->field_0x11 = 0;
            curveTrack->mFlags &= ~0x40000;
            curveTrack->mFlags |= 0x4000000;
            UpdateTrackScale(curveTrack, curveScaled);
            track = mESim->mAnimController.SetTrackAnim((eTrackFlags)2, ref->mId, 4, -1.0f, &old);
        } else {
            track = mESim->mAnimController.SetTrackAnim((eTrackFlags)2, ref->mId, 4, -1.0f, &old);
        }
    }
    if (curveTrack && track) {
        mESim->mAnimController.SetTrackIntensity(curveTrack, 0.0001f, false);
        mESim->mAnimController.SetTrackPhaseLock(curveTrack, track, 0.0f);
    }
    UpdateTrackScale(track, scaled);
    SetSkillName(ref);
    if (old) {
        if (mMonitoredTrack)
            DetachMonitoredTrackInline();
        mMonitoredTrack = old;
        if (old->mFlags & 0x20000000)
            track->mFlags |= 0x20000000;
        if (mAnimFlags & 0x40000000)
            SetupWalkRunCurveBlendTrack(track);
        else if (!IsSmoothRouteEnabled())
            DetachMonitoredTrackInline();
        else
            mAnimFlags |= 4;
        if (!(mAnimFlags & 0x40000000) && mPerson->IsPet())
            mSpeedRatio = 1.0f;
    }
    mAnimFlags |= 2;
    mAnimFlags &= ~0x40000000;
}

inline void SAnimator2::initWalkRunFadeOut()
{
    const AnimRef *ref;
    bool scaled;
    EACTrack *old = 0;
    GetStdAnimRef(mPerson, GetLocomotionAnimIndex((StdAnimIdx)3), ref, scaled);
    UpdateTrackScale(mESim->mAnimController.SetTrackAnim((eTrackFlags)1, ref->mId, 4, -1.0f, &old), scaled);
    SetSkillName(ref);
    if (old) {
        if (mMonitoredTrack)
            DetachMonitoredTrackInline();
        mMonitoredTrack = old;
    }
}

void SAnimator2::handleWalkRunAnimation()
{
    if (mFollowStage == 3) {
        if (!(mESim->mAnimController.ExecutingFlags() & 2))
            mAnimFlags &= ~2;
        if (!(mAnimFlags & 2))
            initWalkRun();
        if (mAnimFlags & 4) {
            if (mMonitoredTrack) {
                f32 intensity = 1.0f - mSpeedRatio;
                if (intensity < 0.0001f)
                    intensity = 0.0f;
                mESim->mAnimController.SetTrackIntensity(mMonitoredTrack, intensity, false);
                if (0.0f == intensity) {
                    mMonitoredTrack = 0;
                    mAnimFlags &= ~4;
                }
            }
        } else if (mAnimFlags & 8) {
            if ((mESim->mAnimController.ExecutingFlags() & 1) == 0)
                initWalkRunFadeOut();
            if (mMonitoredTrack) {
                f32 intensity = mSpeedRatio;
                if (intensity < 0.0001f)
                    intensity = 0.0f;
                mESim->mAnimController.SetTrackIntensity(mMonitoredTrack, intensity, false);
                if (0.0f == intensity) {
                    mMonitoredTrack = 0;
                    mAnimFlags &= ~8;
                }
            }
        }
        f32 rate;
        if (mMonitoredTrack && (mMonitoredTrack->mFlags & 2)) {
            if (mWalkRunStyle == 1 || mWalkRunStyle == 2) {
                rate = GetMovementVelocityFromStyle((eWalkRunStyle)mWalkRunStyle) / mClipVelocity[1] * GetTrackScaleVelocityFactor();
            } else {
                rate = GetTrackScaleVelocityFactor();
            }
        } else if (mWalkRunStyle == 0) {
            rate = GetMovementVelocityFromStyle((eWalkRunStyle)mWalkRunStyle) / mClipVelocity[0] * mSpeedRatio * GetTrackScaleVelocityFactor();
        } else if (mWalkRunStyle == 1 || mWalkRunStyle == 2) {
            rate = GetMovementVelocityFromStyle((eWalkRunStyle)mWalkRunStyle) / mClipVelocity[1] * mSpeedRatio * GetTrackScaleVelocityFactor();
        } else {
            rate = GetTrackScaleVelocityFactor() * mSpeedRatio;
        }
        mESim->mAnimController.SetTrackSpeed((eTrackFlags)0x20000, mPlayRate * mPauseMultiplier * rate);
        field_0x230 = 1;
    } else {
        field_0x22c = 0.0f;
        field_0x230 = 0;
    }
}

// Starts the clip for a turn on the spot, at the speed the Sim turns at (GetTurnRate has the same
// numbers).
void SAnimator2::handleTurnAnimation()
{
    if (!(mESim->mAnimController.ExecutingFlags() & 0xc))
        mAnimFlags &= ~0x10;
    if (mAnimFlags & 0x10)
        return;
    if (mPortalState == 2 || (mPortalState == 1 && mAnimState == 3))
        return;
    const AnimRef *ref;
    bool flipped;
    bool mirrored;
    getTurnSkillIDInline(ref, field_0x1c4, flipped, mirrored);
    u32 flags = 0;
    if (mAnimState == 2 || mAnimState == 0x11) {
        flags = 4;
    } else if (mAnimState == 3 || mAnimState == 0xf) {
        flags = 8;
        if (mAnimState & 3)
            mAnimFlags |= 0x10000000;
    } else if (IsDirectControlEnabled()) {
        flags = mESim->mAnimController.ExecutingFlags() & 2 ? 8 : 4;
    }
    f32 blend;
    if (mESim->mAnimController.ExecutingFlags() & flags)
        blend = BlendingTweakTool::kTurnToTurnBlendTime;
    else
        blend = BlendingTweakTool::kOtherToTurnBlendTime;
    SetSkillName(ref);
    EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)flags, ref->mId, -1, blend, 0);
    UpdateTrackScale(track, mirrored);
    if (mAnimFlags & 0x10000000)
        mESim->mAnimController.SetTrackCleanup(track, TrackCleanup, (u32)this, 1);
    mESim->mAnimController.SetTrackPos(track, 0.0f, true);
    if (flipped)
        track->mFlags |= 0x20000000;
    track->field_0x11 = 1;
    mAnimFlags |= 0x10;
    f32 rate;
    if (mAnimState == 0xc) {
        f32 factor = DirectControlTweakTool::kTurnRateInPlace / mTurnRate;
        mESim->mAnimController.SetTrackSpeed(track, mPlayRate * mPauseMultiplier * factor);
    } else {
        if (mPerson->IsPet()) {
            f32 speed;
            if (!IsSmoothRouteEnabled() && mFollowStage == 1)
                speed = 11.309734f;
            else
                speed = 3.7699115f;
            rate = speed / mTurnRate;
        } else if (mPerson->IsChimp() || mPerson->IsBoar()) {
            f32 speed = 3.0159292f;
            rate = speed / mTurnRate;
            if (mFollowStage != 1)
                rate = mTurnRate;
        } else {
            rate = 6.9115043f / mTurnRate;
        }
        mESim->mAnimController.SetTrackSpeed(track, mPlayRate * mPauseMultiplier * rate);
    }
}
