#include "game/animation/AdultSimAnimator.h"

#include "engine/manager/EAnimManager.h"
#include "game/animation/SAnimator2Inlines.h"
#include "game/animation/TweakTools.h"

// A grown-up Sim's route speed for each walk/run style, in sixteenths of a tile per second, from
// the tweak values: walk 28.8 (1.8 tiles a second), run 60.8 (3.8 tiles), free-move walk and run
// the same, sidestep 24. Styles 3 and 4 use the speed measured from their clips.
f32 AdultSimAnimator::GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style)
{
    f32 velocity = MiscTweakTool::kSimMoveWalkVelocity;
    switch (style) {
    case 0:
        velocity = MiscTweakTool::kSimMoveWalkVelocity;
        break;
    case 8:
        velocity = DirectControlTweakTool::kFreeMoveWalkVelocity;
        break;
    case 3:
        velocity = mClipVelocity[5];
        break;
    case 4:
        velocity = mClipVelocity[6];
        break;
    case 1:
    case 2:
        velocity = MiscTweakTool::kSimMoveRunVelocity;
        break;
    case 9:
        velocity = DirectControlTweakTool::kFreeMoveRunVelocity;
        break;
    case 5:
    case 7:
        velocity = 0.0f;
        break;
    case 6:
        velocity = DirectControlTweakTool::kRoutingSidestepVelocity;
        break;
    }
    return velocity;
}

// Three bone indices per IK chain (0 to 3). The Wii calls SAnimator2's version first, which
// clears them; PS2 has the three stores inline.
void AdultSimAnimator::GetAllIKBoneIndices(SAnimator2::eIKBones bones, u32 &a, u32 &b, u32 &c)
{
    a = 0;
    b = 0;
    c = 0;
    switch (bones) {
    case 0:
        a = 0x28;
        b = 0x29;
        c = 0x2a;
        break;
    case 1:
        a = 0x4;
        b = 0x5;
        c = 0x6;
        break;
    case 2:
        a = 0x30;
        b = 0x31;
        c = 0x32;
        break;
    case 3:
        a = 0x8;
        b = 0x9;
        c = 0xa;
        break;
    }
}

#ifdef NON_MATCHING
// All three: the game still loads the node info pointer GetNodeCount tests, though nothing
// uses the count (2 words missing, the rest lines up). Tried: the count in a local, an empty
// test on it, the test written out, a short or byte return, a for loop.
void AdultSimAnimator::lockCarryArmNodes(f32 *weights, EACTrack *track)
{
    GetAnimController()->GetNodeCount();
    GetAnimController()->SetTrackBlendFactors(track, weights);
}

void AdultSimAnimator::lockCarryArmNodes(f32 *weights, int a)
{
    GetAnimController()->GetNodeCount();
    GetAnimController()->SetTrackBlendFactors((eTrackFlags)a, weights);
}

void AdultSimAnimator::lockHandsUpCarryNodes()
{
    GetAnimController()->GetNodeCount();
    GetAnimController()->SetTrackBlendFactors((eTrackFlags)0x800, s_DualArmCarryIndexArray);
}
#endif

#ifdef NON_MATCHING
// Every word matches, but it needs EAnimController's SetTrackBlendFactors(EACTrack *, f32 *),
// 0x403E60, which the class doesn't declare yet.
void AdultSimAnimator::SetFXNodeArrayBlendFactor(EACTrack *track)
{
    GetAnimController()->SetTrackBlendFactors(track, s_FXNodeIndexArray);
}
#endif

AdultSimAnimator::~AdultSimAnimator()
{
    if (mIdleFlags & 2) {
        const AnimRef *ref;
        bool mirrored;
        GetStdAnimRef(mPerson, (StdAnimIdx)0x26, ref, mirrored);
        _animman.DelRefAsync(ref->mId, 1);
        mIdleFlags &= ~2;
    }
    for (u32 i = 0; i < 4; i++) {
        if (mIKData[i]) {
            delete mIKData[i];
            mIKData[i] = 0;
        }
    }
}

AdultFemaleSimAnimator::~AdultFemaleSimAnimator()
{
}

// Starts the clip for something held in one hand, or overhead, or fades it out when there is none. 2 while
// the clip loads.
long AdultSimAnimator::CarryBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref, StackElem *elem)
{
    bool mirrored = false;
    f32 blendTime = 0.0f;
    if (param->GetBehavior() == 5)
        blendTime = BlendingTweakTool::kCarryBlendTime;
    if (anim == 0) {
        if (mESim->mAnimController.IsTrackValid((eTrackFlags)0x800))
            mESim->mAnimController.SetTrackBlendSmooth((eTrackFlags)0x800, 0.0f, blendTime, 0.01f);
        if (mAnimFlags & 0x800) {
            mAnimFlags |= 0x8000;
            mAnimFlags &= ~0x800;
        } else {
            mAnimFlags &= ~0x4000;
        }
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
    EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)0x800, ref->mId, -1, -1.0f, 0);
    if (mirrored)
        mESim->mAnimController.SetTrackScale(track, MiscTweakTool::kTrackScale);
    mESim->mAnimController.SetTrackIntensity(track, 0.0001f, true);
    mESim->mAnimController.SetTrackBlendSmooth(track, 1.0f, blendTime, 0.01f);
    if (ref->mId == 0xf5548783)
        lockHandsUpCarryNodes();
    else
        lockCarryArmNodes(s_RightArmCarryIndexArray, track);
    if (param->GetBackwards() == 1) {
        mESim->mAnimController.SetTrackSpeed(track, -mPlayRate);
        mESim->mAnimController.SetTrackPos(track, 1.0f, true);
    } else {
        mESim->mAnimController.SetTrackSpeed(track, mPlayRate);
    }
    mAnimFlags |= 0x4000;
    mAnimFlags &= ~0x800;
    UpdateAnimationValidityInline();
    return 1;
}
