#include "game/animation/AwarenessManager.h"

#include "engine/manager/EAnimManager.h"
#include "game/animation/SAnimator2.h"
#include "game/animation/TweakTools.h"
#include "game/simulator/core/Lot.h"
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
    field_0x5c = 0;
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
    field_0x5c = 0;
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
