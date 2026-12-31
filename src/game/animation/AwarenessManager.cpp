#include "game/animation/AwarenessManager.h"

#include "common/EGlobal.h"
#include "engine/manager/EAnimManager.h"
#include "game/animation/AdultSimAnimator.h"
#include "game/animation/SAnimator2Inlines.h"
#include "game/animation/TweakTools.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"

// Starts looking at an object, if the Sim isn't aware of one already.
int AwarenessManager::SetAwareOfObject(cXObject *object)
{
    if (mObject == 0 && object) {
        mObject = object;
        field_0x20 = 1;
        mFlags = (mFlags | 0x20) & ~0x800;
        return 1;
    }
    return 0;
}

int AwarenessManager::SetAwareOfObjectKilled(cXObject *object)
{
    if (mObject && mObject == object) {
        mFlags |= 0x800;
        return 1;
    }
    return 0;
}

int AwarenessManager::ClearAwareOfObject(cXObject *object)
{
    if (object == mObject) {
        if (mFlags & 0x20) {
            mObject = 0;
            mTarget = EVec3(0.0f);
            mFlags = (mFlags | 8) & ~0x20;
        }
        return 1;
    }
    return 0;
}

void AwarenessManager::Init(SAnimator2 *animator, EAnimController *controller)
{
    mController = controller;
    mAnimator = animator;
    mBones[0] = animator->mBones[2];
    mBones[1] = animator->mBones[4];
    mTimeMultiplier = animator->mPlayRate;
    mPauseMultiplier = animator->mPauseMultiplier;
    mPerson = animator->mPerson;
    mESim = animator->mESim;
    mAngle = EVec3(0.0f);
    mLookupDelay = rand() * (AwarenessTweakTool::kAwarenessLookupDelay * 4.656613e-10f);
    field_0x1c = -1;
    field_0x20 = 0;
    mObject = 0;
    mTarget = EVec3(0.0f);
    field_0x54 = -1;
    mInfluenceAnim = 0;
    field_0x58 = 0.0f;
    mPendingCarryAnim = 0;
    field_0x50 = 0;
    mFlags &= ~0x800;
}

// The function's body; the destructor contains it too.
inline void AwarenessManager::ClearPendingCarryAnimInline()
{
    if (mPendingCarryAnim) {
        _animman.DelRefAsync(mPendingCarryAnim, 1);
        mFlags &= ~0x1000;
        field_0x54 = -1;
        mPendingCarryAnim = 0;
    }
}

void AwarenessManager::Reset()
{
    ClearPendingCarryAnim();
    MemoryAwarenessClearAction();
    StopPassiveInfluenceAnimation();
    if (mFlags & 0x200)
        endAutoCarry();
    mAngle = EVec3(0.0f);
    mLookupDelay = rand() * (AwarenessTweakTool::kAwarenessLookupDelay * 4.656613e-10f);
    field_0x1c = -1;
    field_0x20 = 0;
    mObject = 0;
    mTarget = EVec3(0.0f);
    mInfluenceAnim = 0;
    field_0x58 = 0.0f;
    mFlags &= 1;
}

void AwarenessManager::ClearPendingCarryAnim()
{
    ClearPendingCarryAnimInline();
}

// Run while the Sim is in the world and its model is loaded, never for an animal. A paused game
// only turns the head the rest of the way.
void AwarenessManager::AwarenessCheck(u32 time)
{
    if (mPerson->IsChimp() || mPerson->IsBoar())
        return;
    bool paused = GetSimulator()->GetSpeedMultiplier() == 0.0f;
    if (mPerson->IsInWorldOutOfLine() && mESim->mModelLoaded) {
        if (!paused) {
            if (!(mFlags & 1))
                RelationshipAwarenessCheck(time);
            PassiveInfluenceAwarenessCheck(time);
            RainAwarenessCheck();
        }
        UpdateAwarenessAngle(time);
    }
}

// Whether a walk of this many metres becomes a run: 4 or more under the player's control,
// otherwise 5 or more, and only while simulator global 2 is set.
bool AwarenessManager::AwarenessAutoRunCheck(f32 distance) const
{
    bool run = false;
    if (mFlags & 1) {
        if (distance >= 4.0f)
            run = true;
    } else if (GetSimulator()->GetGlobal(2)) {
        if (distance >= 5.0f)
            run = true;
    }
    return run;
}

AwarenessManager::~AwarenessManager()
{
    ClearPendingCarryAnimInline();
    MemoryAwarenessClearAction();
    StopPassiveInfluenceAnimation();
    if (mFlags & 0x200)
        endAutoCarry();
}

// Global 2 tells the trees that it rains.
void AwarenessManager::SetIsRaining(bool raining)
{
    if (gSimulator)
        gSimulator->SetGlobal(2, raining);
}

void AwarenessManager::handleAwarenessAnimations(u32 state)
{
    handleMemoryAwarenessAnimation(state);
    handleAwarenessTurningAnimation();
    handlePassiveInfluenceAnimation(state);
}

void AwarenessManager::SetPlayerControl(bool control)
{
    if (control == true)
        mFlags |= 1;
    else
        mFlags &= ~1;
}

// Starts or stops the procedural track that turns the head: bit 1 while there is a target, bit 2
// to start the track and bit 3 to stop it.
void AwarenessManager::handleAwarenessTurningAnimation()
{
    if (mFlags & 2) {
        if (mFlags & 4) {
            if (field_0x20 == 1)
                mController->SetProceduralTrack((eTrackFlags)0x4000, 0, AwarenessAnimateHeadLeadsMotion, this);
            else
                mController->SetProceduralTrack((eTrackFlags)0x4000, 0, AwarenessAnimateTorsoLeadsMotion, this);
            mFlags &= ~4;
        }
    } else if (mFlags & 8) {
        mController->StopTrack((eTrackFlags)0x4000);
        mFlags &= ~8;
    }
}

// 0 when the player's Sim is in the same room, near and in front, otherwise -1.
int AwarenessManager::CanSeePlayer()
{
    int index = -1;
    cXPerson *player = _globals.mPlayerPerson;
    if (player && mPerson->mCurrentRoom == player->mCurrentRoom
        && mPerson->CalcShortDistance(player) < AwarenessTweakTool::kInfluenceTileDistance) {
        f32 angle = GetDeltaAngleToTargetObject(player);
        f32 limit = AwarenessTweakTool::kAwarenessMaxAllowableAngle;
        if (CallFabsf(angle) <= limit)
            index = 0;
    }
    return index;
}

void AwarenessManager::RelationshipAwarenessCheck(u32 time)
{
    MemoryAwarenessCheck(time);
}

// Holds something over the head in the rain.
void AwarenessManager::RainAwarenessCheck()
{
    if (mPerson->IsChimp() || mPerson->IsBoar())
        return;
    if (shouldAutoCarry()) {
        if (!(mFlags & 0x200))
            startAutoCarry();
    } else {
        ClearPendingCarryAnimInline();
        if (mFlags & 0x200)
            endAutoCarry();
    }
}

bool AwarenessManager::shouldAutoCarry()
{
    bool carry = false;
    if (mPerson->GetMotive(4) > 0.0f && mAnimator->GetPortalMode() != 1
        && !(mController->ExecutingFlags() & 0x10) && mESim->IsAdult() == true && !mPerson->IsGhost()
        && (!mPerson->GetCurrentInteractionStackObject() || mPerson->GetCurrentRoute()))
        carry = true;
    return carry;
}

// Drops the prop held over the head: bit 10 says which of the two it is.
void AwarenessManager::endAutoCarry()
{
    int index = 0;
    while (index != -1) {
        if (mFlags & 0x400)
            index = mAnimator->getIndexOfPropID(0x1f5afffd);
        else
            index = mAnimator->getIndexOfPropID(0x8919f4c7);
        if (index >= 0) {
            mAnimator->RemoveProp(index);
            mPerson->field_0x218 = 0;
            mFlags &= ~0x200;
        }
    }
    mFlags &= ~0x400;
    if (mController->IsTrackValid((eTrackFlags)0x1000))
        mController->SetTrackBlendSmooth((eTrackFlags)0x1000, 0.0f, BlendingTweakTool::kCarryBlendTime, 0.01f);
}

// Flag bit 6 while the clip loads, bit 8 while it plays.
void AwarenessManager::StopPassiveInfluenceAnimation()
{
    if (mFlags & 0x40) {
        const AnimRef *ref = mInfluenceAnim;
        mFlags &= ~0x40;
        if (ref) {
            if (_animman.GetRef(ref->mId))
                _animman.DelRef(ref->mId, 1);
            else
                _animman.DelRefAsync(ref->mId, 1);
        }
    }
    if (mFlags & 0x100) {
        if (mController->IsTrackValid((eTrackFlags)0x200))
            mController->SetTrackBlendSmooth((eTrackFlags)0x200, 0.0f, BlendingTweakTool::kAwarenessBlendTime, 0.01f);
    }
    u32 flags = mFlags;
    mInfluenceAnim = 0;
    mFlags = flags & ~0x100;
    if (flags & 0x80) {
        mObject = 0;
        mTarget = EVec3(0.0f);
        mFlags = (mFlags | 8) & ~0x80;
    }
}

int AwarenessManager::StartPassiveInfluenceAnimation(const AnimRef *ref)
{
    int started = 0;
    if (!(mFlags & 0x100) && !mController->IsTrackValid((eTrackFlags)0x200) && ref) {
        if (_animman.GetRef(ref->mId)) {
            EACTrack *track = mController->SetTrackAnim((eTrackFlags)0x200, ref->mId, -1, -1.0f, 0);
            if (mFlags & 0x40)
                _animman.DelRef(ref->mId, 1);
            track->field_0x11 = 0;
            mController->SetTrackIntensity(track, kAwarenessSmallEpsilon, true);
            mController->SetTrackBlendSmooth(track, 1.0f, BlendingTweakTool::kAwarenessBlendTime, 0.01f);
            mController->SetTrackBlendFactors(track, AdultSimAnimator::s_UpperBodyIndexArray);
            started = 1;
            field_0x58 = 0.0f;
            mFlags = (mFlags & ~0x40) | 0x100;
        } else if (!(mFlags & 0x40)) {
            _animman.EResourceManager::AddRefAsync(ref->mId);
            mFlags |= 0x40;
        }
    }
    return started;
}

inline bool AwarenessManager::ShouldAwarenessBeActive(u32 state)
{
    bool active = true;
    if (state == 5) {
        active = false;
    } else if (mPerson->GetCurrentInteractionStackObject() && !mAnimator->IsRouting()) {
        active = false;
    } else if (mPerson->GetPersonData(0x1d) > 0) {
        active = false;
    } else {
        EACTrack *track = mController->GetMainTrack();
        if (!track || (track->field_0x8 & 0x200))
            active = false;
    }
    return active;
}

inline bool AwarenessManager::IsMemoryAwarenessAnimDoneInline()
{
    int track = 0x400;
    bool done = false;
    if (field_0x20 == 3)
        track = 0x80;
    if (field_0x20 > 1 && !(mFlags & 0x10) && mController->IsTrackAnimComplete((eTrackFlags)track))
        done = true;
    return done;
}

bool AwarenessManager::IsMemoryAwarenessAnimDone()
{
    return IsMemoryAwarenessAnimDoneInline();
}

bool AwarenessManager::IsTimeToCheckMemoryAwareness(u32 state)
{
    bool check = false;
    f32 step = _dt * mTimeMultiplier * mPauseMultiplier;
    if (0.0f != step && !mObject) {
        mLookupDelay += step;
        if (mLookupDelay > AwarenessTweakTool::kAwarenessLookupDelay) {
            mLookupDelay = 0.0f;
            if (ShouldAwarenessBeActive(state) == true)
                check = true;
        }
    }
    return check;
}

void AwarenessManager::UpdateAwarenessAngle(u32 time)
{
    if (mObject) {
        if (!(mFlags & 0x800) && ShouldAwarenessBeActive(time) && !IsMemoryAwarenessAnimDoneInline()
            && SetAwarenessTargetAngle(mObject)) {
            if (!(mFlags & 2))
                mFlags |= 6;
        } else {
            MemoryAwarenessClearAction();
            StopPassiveInfluenceAnimation();
        }
    } else {
        mTarget = EVec3(0.0f);
    }
}

#ifdef NON_MATCHING
// 15 of 86 words: the same instructions, with the turn rate loaded before the rotation's
// zeros instead of after them. Tried: the rate read in the loop, as a const, at four places
// before it, and the rotation set by constructor, by hand and through a pointer.
// Turns mAngle toward mTarget and returns the part of it within the limit, for the first bone.
EQuat AwarenessManager::GetFirstNodeRotation(f32 time, const EVec3 &limit)
{
    EVec3 next;
    EQuat rotation;
    EVec3 clamped;
    rotation.Id();
    f32 rate = AwarenessTweakTool::kAwarenessAngleTurnRate;
    for (int i = 0; i <= 2; i++) {
        if (mAngle[i] != mTarget[i]) {
            f32 step = time * rate;
            if (mTarget[i] - mAngle[i] < 0.0f)
                step = -step;
            next[i] = mAngle[i] + step;
            if ((mAngle[i] < mTarget[i] && next[i] >= mTarget[i])
                || (mAngle[i] > mTarget[i] && next[i] <= mTarget[i]))
                mAngle[i] = mTarget[i];
            else
                mAngle[i] = next[i];
        }
        clamped[i] = mAngle[i];
        if (clamped[i] > limit[i])
            clamped[i] = limit[i];
        else if (clamped[i] < -limit[i])
            clamped[i] = -limit[i];
    }
    rotation.Set(clamped.x, clamped.y, clamped.z);
    return rotation;
}
#endif

// The rest of the turn, past the limit, for the second bone.
EQuat AwarenessManager::GetSecondNodeRotation(const EVec3 &limit) const
{
    EQuat rotation;
    rotation.Id();
    EVec3 rest;
    for (int i = 0; i <= 2; i++) {
        rest[i] = 0.0f;
        if (mAngle[i] > limit[i])
            rest[i] = mAngle[i] - limit[i];
        else if (mAngle[i] < -limit[i])
            rest[i] = mAngle[i] + limit[i];
    }
    rotation.Set(rest.x, rest.y, rest.z);
    return rotation;
}

void AwarenessManager::ClearPendingMemoryAwarenessAnim()
{
    if (mFlags & 0x10) {
        if (field_0x50)
            _animman.DelRefAsync(field_0x50, 1);
        field_0x50 = 0;
        mFlags &= ~0x10;
    }
}

cXObject *AwarenessManager::GetPlayerObject(int) const
{
    return (cXObject *)_globals.mPlayerPerson;
}

// The torch or the umbrella in the Sim's left hand: the one it holds, else one the tribe has.
void AwarenessManager::startAutoCarry()
{
    u32 prop = 0;
    int clip = 0;
    int index = -1;
    EACTrack *track = 0;
    const AnimRef *ref = 0;
    if (mFlags & 0x1000) {
        if (!_animman.GetRef(mPendingCarryAnim))
            return;
        track = mController->SetTrackAnim((eTrackFlags)0x1000, mPendingCarryAnim, -1, -1.0f, 0);
        if (field_0x54 != -1)
            mAnimator->AddProp(field_0x54, true);
        ClearPendingCarryAnimInline();
    } else {
        index = mAnimator->getIndexOfPropID(0x8919F4C7);
        if (index != -1) {
            clip = 0xf;
            prop = 0x8919F4C7;
        }
        if (index == -1) {
            index = mAnimator->getIndexOfPropID(0x1F5AFFFD);
            if (index != -1) {
                clip = 0xb;
                prop = 0x1F5AFFFD;
            }
        }
        if (index == -1) {
            InventoryItems *items = mPerson->GetNeighbor()->GetFamily()->GetInventory();
            if (items->GetTokenItemCount(0x18)) {
                mAnimator->getIndexOfPropID(0x1F5AFFFD);
                clip = 0xb;
                prop = 0x1F5AFFFD;
                mPerson->field_0x218 = 2;
            } else if (items->GetTokenItemCount(0x8b)) {
                mAnimator->getIndexOfPropID(0x8919F4C7);
                clip = 0xf;
                prop = 0x8919F4C7;
                mPerson->field_0x218 = 1;
            }
        }
        if (!clip)
            return;
        bool mirrored;
        GetStdAnimRef(mPerson, (StdAnimIdx)clip, ref, mirrored);
        if (ref) {
            _animman.EResourceManager::AddRefAsync(ref->mId);
            mFlags |= 0x1000;
            mPendingCarryAnim = ref->mId;
            field_0x54 = prop;
            return;
        }
    }
    if (track) {
        mController->SetTrackIntensity(track, kAwarenessSmallEpsilon, true);
        mController->SetTrackSpeed(track, mTimeMultiplier);
        mController->SetTrackBlendSmooth(track, 1.0f, BlendingTweakTool::kCarryBlendTime, 0.01f);
        mAnimator->lockCarryArmNodes(AdultSimAnimator::s_LeftArmCarryIndexArray, track);
    }
    mFlags |= 0x200;
    if (mAnimator->getIndexOfPropID(0x1F5AFFFD) >= 0)
        mFlags |= 0x400;
}

// Wii: cXObject::GetMiscFlag and SpriteSlot::GetSpriteID, functions there.
static inline bool GetMiscFlag(const cXObject *object, int flag) { return (object->mMiscFlags & flag) != 0; }
static inline int GetSpriteID(const SpriteSlot *slot) { return slot->mSpriteID; }

// Ends what the Sim is aware of: the turn towards it, its clip and its balloon, and the person
// that is the object is told.
void AwarenessManager::MemoryAwarenessClearAction()
{
    if (mFlags & 0x10) {
        if (field_0x50)
            _animman.DelRefAsync(field_0x50, 1);
        field_0x50 = 0;
        mFlags &= ~0x10;
    }
    if ((mAnimator && mAnimator->mFollowStage == 6) || mAnimator->mFollowStage == 7)
        mAnimator->setAwarenessFollowEndInline();
    if (mController && mController->mTracks && mController->IsTrackValid((eTrackFlags)0x400))
        mController->SetTrackBlendSmooth((eTrackFlags)0x400, 0.0f, BlendingTweakTool::kAwarenessBlendTime, 0.01f);
    if (mFlags & 2) {
        mTarget = EVec3(0.0f);
        mFlags |= 8;
    }
    if ((GetMiscFlag(mPerson, 0x40) || GetMiscFlag(mPerson, 0x800)) && !(mFlags & 0x80) && !(mFlags & 0x800) && mObject) {
        cXPerson *person = mObject->GetPerson();
        if (person)
            person->SetAwareOfObjectKilled(mPerson);
    }
    if (mObject && !(mFlags & 0x80) && !(mFlags & 0x20) && !(mFlags & 0x800)) {
        cXPerson *person = mObject->GetPerson();
        if (person)
            person->ClearAwareOfObject(mPerson);
    }
    mFlags &= ~0x20;
    mFlags &= ~0x80;
    mObject = 0;
    field_0x1c = -1;
    field_0x20 = 0;
    mTarget = EVec3(0.0f);
    if (mPerson) {
        SpriteSlot *slot = mPerson->GetSpriteSlot(0);
        if (slot->IsActive()) {
            bool memory = false;
            if (GetSpriteID(slot) >= 0x387 && GetSpriteID(slot) <= 0x38e)
                memory = true;
            if (memory || ((slot->mOptions >> 7) & 1))
                slot->mOptions |= 0x28;
        }
    }
}
