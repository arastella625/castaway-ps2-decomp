#include "game/animation/SAnimator2.h"

#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core2/cXPerson.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/EModelManager.h"
#include "game/animation/AwarenessManager.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core/Lot.h"
#include "common/EASTLTreeTypes.h"

// Primitive 0x2c on a Sim. It returns 2 and waits while an animation plays. An animation event
// is a return of 0, and the end of the animation a return of 1.
long SAnimator2::TryAnimate(StackElem *elem, const AnimateNewParam *param)
{
    long result = -1;
    int event = 0;
    const AnimRef *ref = 0;
    bool second = false;
    int behavior = param->GetBehavior();

    if (!mESim->mModelLoaded)
        return 2;
    if (!PendingAnimationLoaded(result, param))
        return result;
    bool preloaded;
    result = PreloadOnly(preloaded, param, ref, elem);
    if (preloaded)
        return result;
    s16 anim = param->mAnim;
    if (mESim->HasQueuedOperation() || mESim->mPendingAnim != -1) {
        result = 2;
        UpdateAnimationValidity();
        return result;
    }
    mAnimFlags &= ~0x2000;
    if (param->GetUsesStackVar())
        anim = elem->GetParams()[0];
    mESim->DrawSim(true);
    switch (behavior) {
    case 1:
        return BackgroundBehavior(param, anim, ref);
    case 4:
        return FXAnimationBehavior(param, anim, ref, elem);
    case 2:
    case 5:
        return CarryBehavior(param, anim, ref, elem);
    case 3:
        second = true;
        break;
    }
    if (anim == 0)
        return TurnOffAnim();
    mAnimating = 1;
    if (ProcessAnimatePrimitiveNotEntered(result, param, ref, elem, second, param->GetMirrored()))
        return result;
    if (DequeueAnimEvent(&event))
        return ProcessDequeueEvent(param, event, elem);
    return ProcessNoDequeueEvent(param, event, elem);
}


// Bit 7 of Animate's flags: ask for the animation to load and go no further.
long SAnimator2::PreloadOnly(bool &preloaded, const AnimateNewParam *param, const AnimRef *&ref, StackElem *elem)
{
    preloaded = false;
    long result = -1;
    if (param->mFlags >> 7) {
        bool second;
        if (resolveSkillForPrimitive(elem, param, ref, second) == -1) {
            preloaded = true;
            return 1;
        }
        PreloadEvents(ref);
        result = 0;
        int loaded = _animman.PreloadResource(ref->mId);
        preloaded = true;
        if (loaded)
            result = 1;
    }
    return result;
}

// Wii: the costume's model name for an outfit. Outfit 2 is a swimsuit, one of three at random;
// outfit 3 has no costume on PS2 (the Wii's table has an eleventh entry).
const char *SAnimator2::GetCostumeName(SAnimator::OutfitS2C outfit)
{
    switch (outfit) {
    case 1:
        return "naked";
    case 2:
        switch (rand() % 3) {
        case 0:
            return "swimsuit";
        case 1:
            return "swimsuit2";
        case 2:
            return "swimsuit3";
        }
        return 0;
    case 4:
        return "marriage";
    case 5:
        return "PJ";
    case 6:
        return "workout";
    case 7:
        return "sci_fi_jumpsuit";
    case 8:
        return "yeti";
    case 9:
        return "panda";
    case 10:
        return "robot";
    }
    return 0;
}

// Slots 38, 19, 20, 34 and 28: small accessors and empty hooks.
int SAnimator2::GetCurDestNode()
{
    return mCurDestNode;
}

void SAnimator2::ResetCensorship()
{
}

void SAnimator2::SetPixelated(int pixelated)
{
}

f32 SAnimator2::GetRealDir()
{
    return mRealDir;
}

EVec3 &SAnimator2::GetPos()
{
    return mPos;
}

// Slot 44: only the boar tilts.
f32 SAnimator2::GetXRotation()
{
    return 0.0f;
}

void SAnimator2::handleSitToIdleAnimation()
{
}

void SAnimator2::handleMoodAnimations()
{
}

void SAnimator2::lockHandsUpCarryNodes()
{
}

void SAnimator2::lockCarryArmNodes(f32 *weights, EACTrack *track)
{
}

void SAnimator2::lockCarryArmNodes(f32 *weights, int a)
{
}

f32 SAnimator2::GetMinWalkTurnRadius() const
{
    return 0.001f;
}

void SAnimator2::selectIdleOverlay()
{
}

void SAnimator2::startCarry()
{
}

void SAnimator2::SetFXNodeArrayBlendFactor(EACTrack *track)
{
}

bool SAnimator2::IsPlayingSittingAnim()
{
    return false;
}

f32 SAnimator2::GetLeftRightMulFactorForRaycast()
{
    return 1.0f;
}

f32 SAnimator2::GetFrontBackMulFactorForRaycast()
{
    return 1.0f;
}

void SAnimator2::Render(int pass)
{
}

// Slot 10, primitive Change Suit: 2 while the Sim's model or a queued change is still loading.
long SAnimator2::TryChangeSuit()
{
    if (!mESim->mModelLoaded)
        return 2;
    if (mPerson->GetServiceNPC()) {
        mESim->mChangingSuit = 0;
        return 1;
    }
    if (mOutfit == mPerson->GetPersonData(2) && !mESim->HasQueuedOperation() && mESim->mPendingAnim == -1) {
        mESim->mChangingSuit = 0;
        return 1;
    }
    mESim->mChangingSuit = 1;
    return 2;
}

void SAnimator2::UpdateCheckDrawCurtain()
{
    int check = mCheckDrawCurtain;
    if (check == 1) {
        mCheckDrawCurtain = 0;
        if (mPerson->GetPersonData(2))
            mESim->mDrawCurtain = check;
    }
}

void SAnimator2::adjustAnimationPlayRates()
{
    if (mAppliedPlayRate != mPlayRate)
        mESim->mAnimController.SetAllTrackSpeed(mPlayRate);
    mAppliedPlayRate = mPlayRate;
}

void SAnimator2::ResetSuits()
{
}

void SAnimator2::SnapToGrid()
{
    mSnapToGrid = 1;
}

void SAnimator2::ForceLocation()
{
    SnapToGrid();
}

void SAnimator2::SetAnimDisplacements(f32 x, f32 y, f32 direction)
{
}

bool SAnimator2::IsFollowing()
{
    return mFollowMode != 0;
}

bool SAnimator2::IsInterruptable()
{
    return true;
}

int SAnimator2::getPersonX()
{
    return mPerson->mTileX;
}

int SAnimator2::getPersonY()
{
    return mPerson->mTileY;
}

// Always 1: the factor every route speed and walk clip rate is multiplied by.
f32 SAnimator2::GetTrackScaleVelocityFactor()
{
    return 1.0f;
}

void SAnimator2::GetBonePosAndDirForParticle(u32 bone, EMat4 &mat)
{
    mESim->mAnimController.CalcNodeOrient(bone, mat);
}

int SAnimator2::StartParticleEffectFromEdithPrimitive(u32 effect, u32 bone)
{
    return 0;
}

void SAnimator2::PlayBySource(const char *source, s16 anim, int a)
{
    GetSoundPlayer()->PlayBySource(source, anim, a, false);
}

cXObject *SAnimator2::GetAwareOfObject()
{
    return mAwareness->GetAwareOfObject();
}

int SAnimator2::SetAwareOfObject(cXObject *object)
{
    return mAwareness->SetAwareOfObject(object);
}

int SAnimator2::SetAwareOfObjectKilled(cXObject *object)
{
    return mAwareness->SetAwareOfObjectKilled(object);
}

int SAnimator2::ClearAwareOfObject(cXObject *object)
{
    return mAwareness->ClearAwareOfObject(object);
}

// Slot 62: the adult animators carry; the base does nothing and is done.
long SAnimator2::CarryBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref, StackElem *elem)
{
    return 1;
}

void SAnimator2::GetAllIKBoneIndices(eIKBones bones, u32 &a, u32 &b, u32 &c)
{
    a = 0;
    b = 0;
    c = 0;
}

// The route lengths at which a walk switches to a run and back (the boar and chimp have their
// own). The unit isn't proven here.
f32 SAnimator2::GetWalkToRunDistance()
{
    return 16.0f;
}

f32 SAnimator2::GetRunToWalkDistance()
{
    return 32.0f;
}

f32 SAnimator2::ComputeOffset()
{
    if (mFootHeights[1] < mFootHeights[3])
        return mFootHeights[1];
    return mFootHeights[3];
}

// Wii +0x698: the top bit of the flags turns smoothing off.
void SAnimator2::EnableSmoothRoute()
{
    mAnimFlags &= ~0x80000000;
}

bool SAnimator2::IsSmoothRouteEnabled()
{
    if (mAnimFlags & 0x80000000)
        return false;
    if (mWalkRunStyle == 2) {
        DisableSmoothRoute();
        return false;
    }
    if (mLocomotionState == 1) {
        DisableSmoothRoute();
        return false;
    }
    return true;
}

// Watches a Sim walking through a door. While two or more routes are stacked and the path has
// more than two tiles, the next-to-last tile is tested against the Sim's room: outside sets
// state 1; back inside moves 1 to 2 and, unless bit 0 of mAnimFlags is set, starts the NPC's
// auto-run. Without such a path, state 1 moves to 2 the same way. Runs once until reset.
void SAnimator2::UpdatePortalMode()
{
    if (mPortalModeDone)
        return;
    int routes = mPerson->mRoutes.size();
    int tiles = mRoute->size();
    if (routes >= 2 && tiles > 2) {
        FTilePt pt = (*mRoute)[tiles - 2];
        CTilePt tile(pt, mPerson->GetLevelOutOfLine());
        Room *room = GetRoomManager()->GetRoom(mPerson->mCurrentRoom);
        if (room) {
            if (!room->IsTileInRoom(tile)) {
                mPortalState = 1;
            } else {
                switch (mPortalState) {
                case 1:
                    mPortalState = 2;
                    if (!(mAnimFlags & 1))
                        UpdateNPCAutoRun();
                    break;
                case 0:
                    break;
                default:
                    mPortalState = 0;
                    break;
                }
            }
        }
    } else {
        switch (mPortalState) {
        case 1:
            mPortalState = 2;
            if (!(mAnimFlags & 1))
                UpdateNPCAutoRun();
            break;
        case 0:
            break;
        default:
            mPortalState = 0;
            break;
        }
    }
    mPortalModeDone = 1;
}

void SAnimator2::SetIsRaining(bool raining)
{
    AwarenessManager::SetIsRaining(raining);
}
