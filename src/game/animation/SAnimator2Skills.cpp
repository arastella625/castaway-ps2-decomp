#include "game/animation/SAnimator2.h"

#include "common/EGlobal.h"
#include "engine/manager/EAnimManager.h"
#include "game/animation/SAnimator2Inlines.h"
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

// Wii: loadSkillAnim. 1 when the clip is there, 2 when it had to be asked for.
inline int SAnimator2::loadSkillAnim(const AnimRef *ref)
{
    if (ref) {
        u32 id = ref->mId;
        if (id && !_animman.IsLoaded(id)) {
            mPendingAnimID = id;
            PreloadEvents(ref);
            _animman.AddRefAsync(id);
            mNumPendingAnims++;
            return 2;
        }
    }
    return 1;
}

// Picks an idle for the state the person is in: 0 when there is none, 1 when its clip is
// loaded, 2 while it loads.
int SAnimator2::SelectAlgorithmicIdle(const AnimRef *&ref, bool &mirrored)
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
    int result;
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
