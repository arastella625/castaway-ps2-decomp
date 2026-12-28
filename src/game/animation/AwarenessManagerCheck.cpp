// What a Sim notices, and which way it turns its head for it.

#include "game/animation/AwarenessManager.h"

#include "common/EGlobal.h"
#include "engine/manager/EAnimManager.h"
#include "game/animation/AdultSimAnimator.h"
#include "game/animation/AnimProps.h"
#include "game/animation/SAnimator2Inlines.h"
#include "game/animation/TweakTools.h"
#include "game/level/EIStaticModel.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/PassiveInfluenceMap.h"
#include "game/simulator/core2/PassiveInfluencePerson.h"
#include "game/simulator/core2/cXPerson.h"

extern "C" f32 atan2f(f32 y, f32 x);

// The turn to an object that is near and not too far round, and the tilt to its head or its top.
int AwarenessManager::SetAwarenessTargetAngle(cXObject *object)
{
    int canTurn = 0;
    mTarget = EVec3(0.0f);
    if (object && object->IsInWorldOutOfLine()) {
        f32 distance = mPerson->CalcShortDistance(object);
        if (distance < AwarenessTweakTool::kInfluenceTileDistance) {
            f32 angle = GetDeltaAngleToTargetObject(mObject);
            f32 limit = AwarenessTweakTool::kAwarenessMaxAllowableAngle;
            if (CallFabsf(angle) <= limit) {
                mTarget[2] = angle;
                canTurn = 1;
            }
            cXPerson *person = object->GetPerson();
            EVec3 to(0.0f);
            if (person) {
                ((SAnimator2 *)person->mAnimator)->GetBonePos((SAnimator::BoneIdx)2, to);
            } else {
                EIStaticModel *instance = (EIStaticModel *)object->GetISimInstance();
                if (instance)
                    to = instance->GetBounds()->mMax;
            }
            EVec3 from;
            ((SAnimator2 *)mPerson->mAnimator)->GetBonePos((SAnimator::BoneIdx)2, from);
            f32 tilt = atan2f(to[2], distance);
            to[2] = from[2] - to[2];
            if (CallFabsf(tilt) <= AwarenessTweakTool::kAwarenessMaxAllowableLookupAngle)
                mTarget[0] = tilt;
        }
    }
    return canTurn;
}

// How far the Sim would have to turn to face the object. What it carries is where its hand is.
f32 AwarenessManager::GetDeltaAngleToTargetObject(cXObject *object)
{
    EVec2 delta;
    EVec2 pos;
    pos = *(EVec2 *)&mAnimator->GetPos();
    f32 angle;
    if (object->IsContained() && object->GetContainerID() == mPerson->mID) {
        EVec3 hand;
        mAnimator->GetBonePos((SAnimator::BoneIdx)0, hand);
        angle = atan2f(-hand.x, hand.y);
    } else {
        delta.x = object->GetLocationRef().mX - pos.x;
        delta.y = object->GetLocationRef().mY - pos.y;
        angle = mAnimator->getDeltaDirInline(atan2f(-delta.y, delta.x));
    }
    if (CallFabsf(angle) < kAwarenessSmallEpsilon)
        angle = 0.0f;
    return angle;
}

inline int AwarenessManager::SetPendingMemoryAwarenessAnim(int action, int index)
{
    int pending = 0;
    const AnimRef *ref;
    getAwarenessSkillID(action, index, ref);
    if (ref) {
        if (field_0x50 && field_0x50 != ref->mId)
            ClearPendingMemoryAwarenessAnim();
        else if (mFlags & 0x10)
            return 1;
        _animman.EResourceManager::AddRefAsync(ref->mId);
        mFlags |= 0x10;
        pending = 1;
        field_0x50 = ref->mId;
    }
    return pending;
}

#ifdef NON_MATCHING
// Every word but one nop: asm_filter hides the last loop's branch from the assembler, which then
// leaves out its own nop between c.lt.s and bc1t (SAnimator2::rotateAnimation has the same).
// Now and then the Sim looks at the player's Sim and shows what it remembers of it.
void AwarenessManager::MemoryAwarenessCheck(u32 state)
{
    if (mPerson->IsChimp() || mPerson->IsBoar())
        return;
    if (!IsTimeToCheckMemoryAwareness(state))
        return;
    int player = CanSeePlayer();
    if (player == -1)
        return;
    mObject = GetPlayerObject(player);
    mFlags &= ~0x800;
    SetMemoryAwarenessActionToTry(mObject);
    if (field_0x20 == 0) {
        MemoryAwarenessClearAction();
    } else if (SetAwarenessTargetAngle(mObject)) {
        _globals.mPlayerPerson->SetAwareOfObject(mPerson);
        if (field_0x20 == 2) {
            StartMemoryAwarenessAnimation(2, field_0x1c);
        } else if (field_0x20 == 3) {
            if (SetPendingMemoryAwarenessAnim(3, field_0x1c))
                mAnimator->setAwarenessFollowStart(mTarget[2]);
            else
                MemoryAwarenessClearAction();
        } else if (field_0x20 == 1) {
            StartMemoryAwarenessSprite();
        }
    } else {
        MemoryAwarenessClearAction();
    }
}
#endif

// What the Sim feels from the things around it: a clip for it, and the head turned to the thing.
void AwarenessManager::PassiveInfluenceAwarenessCheck(u32 time)
{
    if (mPerson->IsChimp() || mPerson->IsBoar())
        return;
    PassiveInfluenceMap *map = GetFixedWorld()->mPassiveInfluenceMap;
    if (map) {
        int x = mPerson->GetLocationRef().mX >> 4;
        int y = mPerson->GetLocationRef().mY >> 4;
        if (x >= 0)
            GetFixedWorld()->GetXSize();
        if (y >= 0)
            GetFixedWorld()->GetYSize();
        PassiveInfluencePerson *influence = map->NotifySimulator(mPerson, x, y);
        if (time == 0x10)
            return;
        if (influence) {
            u8 kind = influence->pad_0x18[2];
            const AnimRef *ref = influence->mSkillName;
            if (!ref) {
                getPassiveInfluenceSkillID(kind, ref);
                if (kind == 4 && ref) {
                    if (ref->mId != mController->GetTrackAnimId((eTrackFlags)0x200)) {
                        field_0x58 += _dt;
                        if (field_0x58 < AwarenessTweakTool::kTimeBetweenHungerAnims)
                            return;
                    } else if (mController->IsTrackAnimComplete((eTrackFlags)0x200)) {
                        StopPassiveInfluenceAnimation();
                        return;
                    }
                }
            }
            if (kind == 0 || kind == 1 || mPerson->IsCarryingDCObject()
                || mAnimator->shouldUseLowMotiveIdle()) {
                StopPassiveInfluenceAnimation();
            } else if (mFlags & 0x40) {
                if (ref && mInfluenceAnim != ref)
                    StopPassiveInfluenceAnimation();
                else
                    StartPassiveInfluenceAnimation(ref);
            } else {
                mInfluenceAnim = ref;
                StartPassiveInfluenceAnimation(ref);
            }
            if (!mObject || mObject != influence->GetObject()) {
                mObject = influence->GetObject();
                field_0x20 = 1;
                mFlags = (mFlags | 0x80) & ~0x800;
            }
        } else {
            StopPassiveInfluenceAnimation();
        }
    } else {
        StopPassiveInfluenceAnimation();
    }
    if (mObject && (mFlags & 0x80) && !GetObjectModule()->IsValidObject(mObject))
        StopPassiveInfluenceAnimation();
}
