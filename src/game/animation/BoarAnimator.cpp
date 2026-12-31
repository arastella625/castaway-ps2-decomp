#include "game/animation/BoarAnimator.h"

#include "base/core/EVec3Decomp.h"
#include "game/animation/SAnimator2Inlines.h"

extern "C" f32 atan2f(f32 y, f32 x);

// The boar's route speed for each walk/run style, in sixteenths of a tile per second: walk 28.8
// (1.8 tiles a second), run 64 (4 tiles). Styles 3 and 4 use the speed measured from their clips.
// This was first matched as AdultSimAnimator's; the adult's reads the tweak values instead
// (AdultSimAnimator.cpp), and 0x4A7B18, whose slot 53 this is, is the boar's vtable.
f32 BoarAnimator::GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style)
{
    f32 velocity = 28.8f;
    switch (style) {
    case 0:
    case 8:
    case 9:
        velocity = 28.8f;
        break;
    case 3:
        velocity = mClipVelocity[5];
        break;
    case 4:
        velocity = mClipVelocity[6];
        break;
    case 1:
    case 2:
        velocity = 64.0f;
        break;
    case 5:
    case 7:
        velocity = 0.0f;
        break;
    case 6:
        velocity = 24.0f;
        break;
    }
    return velocity;
}

void BoarAnimator::DrawCensor(ERC *erc)
{
}

f32 BoarAnimator::GetMinWalkTurnRadius() const
{
    return 0.12125f;
}

f32 BoarAnimator::GetFrontBackMulFactorForRaycast()
{
    return 2.0f;
}

bool BoarAnimator::IsSmoothRouteEnabled()
{
    return false;
}

void BoarAnimator::handleMoodAnimations()
{
}

f32 BoarAnimator::GetWalkToRunDistance()
{
    return 8.0f;
}

f32 BoarAnimator::GetRunToWalkDistance()
{
    return 64.0f;
}

// The facing, kept in (-pi, pi].
void BoarAnimator::UpdateSimDirection(f32 direction)
{
    mRealDir = direction;
    while (mRealDir > 3.14159265f)
        mRealDir -= 6.2831853f;
    while (mRealDir <= -3.14159265f)
        mRealDir += 6.2831853f;
}

// Three bone indices per IK chain (0 to 3). The Wii calls SAnimator2's version first, which
// clears them; PS2 has the three stores inline.
void BoarAnimator::GetAllIKBoneIndices(SAnimator2::eIKBones bones, u32 &a, u32 &b, u32 &c)
{
    a = 0;
    b = 0;
    c = 0;
    switch (bones) {
    case 0:
        a = 0x12;
        b = 0x13;
        c = 0x14;
        break;
    case 1:
        a = 0x3;
        b = 0x4;
        c = 0x5;
        break;
    case 2:
        a = 0x27;
        b = 0x28;
        c = 0x29;
        break;
    case 3:
        a = 0x9;
        b = 0xa;
        c = 0xb;
        break;
    }
}

BoarAnimator::~BoarAnimator()
{
    for (u32 i = 0; i < 4; i++) {
        if (mIKData[i]) {
            delete mIKData[i];
            mIKData[i] = 0;
        }
    }
}

void BoarAnimator::Update()
{
    UpdateInline();
}

// Wii: GetFootOrientation. The slope between the front and the back feet.
f32 BoarAnimator::GetXRotation()
{
    f32 rise = mFootHeights[0] - mFootHeights[2];
    return atan2f(rise, GetFrontBackMulFactorForRaycast() * 2.0f);
}

f32 BoarAnimator::ComputeOffset()
{
    if (IsFrontBackLower())
        return (mFootHeights[0] + mFootHeights[2]) * 0.5f;
    return mFootHeights[3] <? mFootHeights[1]; // g++'s minimum, which gives the game's min.s
}

// Moves a hand's or a foot's target by how uneven the ground is under it. An animal on all
// fours leans both ways: sideways by the left and right heights, and front to back.
void BoarAnimator::AdjustIKTargetHeight(IKData *data, EMat4 &mat)
{
    f32 delta = GetSocialModeDelta();
    bool frontBack = IsFrontBackLower();
    f32 leftRightDelta = GetIKLeftRightDelta();
    f32 frontBackDelta = GetIKFrontBackDelta();
    if (data->IsLeft()) {
        if (!IsLeftBoneLowerInline()) {
            if (data->IsArm()) {
                f32 total = delta + leftRightDelta;
                if (frontBack && !IsFrontBoneLower())
                    total += frontBackDelta;
                data->AdjustTargetHeight(*(EVec3 *)&mat.m[3][0], total * 0.0625f);
            } else {
                f32 total = delta + leftRightDelta;
                if (frontBack && IsFrontBoneLower())
                    total += frontBackDelta;
                data->AdjustTargetHeight(*(EVec3 *)&mat.m[3][0], total * 0.0625f);
            }
        } else {
            if (data->IsArm()) {
                f32 total = delta;
                if (frontBack && !IsFrontBoneLower())
                    total += frontBackDelta;
                data->AdjustTargetHeight(*(EVec3 *)&mat.m[3][0], total * 0.0625f);
            } else {
                f32 total = delta;
                if (frontBack && IsFrontBoneLower())
                    total += frontBackDelta;
                data->AdjustTargetHeight(*(EVec3 *)&mat.m[3][0], total * 0.0625f);
            }
        }
    } else {
        if (IsLeftBoneLowerInline()) {
            if (data->IsArm()) {
                f32 total = delta + leftRightDelta;
                if (frontBack && !IsFrontBoneLower())
                    total += frontBackDelta;
                data->AdjustTargetHeight(*(EVec3 *)&mat.m[3][0], total * 0.0625f);
            } else {
                f32 total = delta + leftRightDelta;
                if (frontBack && IsFrontBoneLower())
                    total += frontBackDelta;
                data->AdjustTargetHeight(*(EVec3 *)&mat.m[3][0], total * 0.0625f);
            }
        } else {
            if (data->IsArm()) {
                f32 total = delta;
                if (frontBack && !IsFrontBoneLower())
                    total += frontBackDelta;
                data->AdjustTargetHeight(*(EVec3 *)&mat.m[3][0], total * 0.0625f);
            } else {
                f32 total = delta;
                if (frontBack && IsFrontBoneLower())
                    total += frontBackDelta;
                data->AdjustTargetHeight(*(EVec3 *)&mat.m[3][0], total * 0.0625f);
            }
        }
    }
}

// Starts the clip for something held in one hand, or fades it out when there is none. 2 while
// the clip loads.
long BoarAnimator::CarryBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref, StackElem *elem)
{
    f32 blendTime = 0.0f;
    if (param->GetBehavior() == 5)
        blendTime = 0.6f;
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
    bool mirrored;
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

#ifdef NON_MATCHING
// All 237 words are the game's; two nops are missing. One stands between c.le.s and bc1t in the
// loop that adds a turn: asm_filter.py hides the branch of a loop this short, as in SAnimator2's
// rotateAnimation. The other pads the second loop of setPersonDirection and follows from it.
// Turns towards a direction; 1 when it faces it. Standing, the turning clip does it.
int BoarAnimator::rotateAnimation(f32 time, f32 desired, f32 delta)
{
    int done = 0;
    if ((mAnimState != 2 && mAnimState != 3) || mPortalState) {
        f32 step = time * GetTurnRate();
        if (step >= CallFabsf(delta)) {
            mRealDir = desired;
            setPersonDirectionInline(desired);
            done = 1;
        } else {
            mRealDir += SignOf(delta) * step;
            while (mRealDir > 3.1415927f)
                mRealDir -= 6.2831855f;
            while (mRealDir <= -3.1415927f)
                mRealDir += 6.2831855f;
        }
    } else if (mESim->mAnimController.ExecutingFlags() & 0xc) {
        if (mESim->mAnimController.IsTrackAnimComplete((eTrackFlags)0xc)) {
            done = 1;
            mRealDir = desired;
            if (mAnimState == 3)
                setPersonDirectionInline(desired);
        }
        field_0x6c4 = 1;
    }
    if (mPlayRate * mPauseMultiplier >= 2.0f) {
        mRealDir = desired;
        setPersonDirectionInline(desired);
        done = 1;
    }
    return done;
}
#endif

// As SAnimator2's, for an animal that doesn't wade.
f32 BoarAnimator::GetZRotation()
{
    if (mAnimState == 2 || mAnimState == 3) {
        if (GetAnimController()->ExecutingFlags() & 0xc) {
            return mTurnStartDir + field_0xd0 * (GetAnimController()->GetTrackFrame((eTrackFlags)0xc) * 0.033333333f);
        }
        mAnimFlags &= ~0x10;
        return mTurnStartDir;
    }
    if ((mAnimFlags & 4) || (mAnimFlags & 0x10000000)) {
        f32 ratio = 0.0f;
        f32 start = mTurnStartDir;
        f32 direction;
        if (mAnimFlags & 0x10000000) {
            if (mMonitoredTrack && (mMonitoredTrack->mFlags & 0xc)) {
                start += field_0xd0 * mMonitoredTrack->mFrame / mMonitoredTrack->field_0x0;
                ratio = 1.0f - mMonitoredTrack->mIntensity;
            }
        } else {
            ratio = mSpeedRatio;
        }
        if (fabsf(start - mRealDir) > 3.1415927f) {
            if (start < 0.0f)
                direction = start * (1.0f - ratio) + (mRealDir + -6.2831855f) * ratio;
            else
                direction = start * (1.0f - ratio) + (mRealDir + 6.2831855f) * ratio;
        } else {
            direction = start * (1.0f - ratio) + mRealDir * ratio;
        }
        while (direction < -3.1415927f)
            direction += 6.2831855f;
        while (direction > 3.1415927f)
            direction -= 6.2831855f;
        return direction;
    }
    return mRealDir;
}

#ifdef NON_MATCHING
// 3 of 301 words differ, all in the loop that steps to the second node: the game keeps node++ in
// the loop, and GCC here folds it into the offset of the load after it. Tried: every kind of loop and
// counter, the step in an inline, by reference and by address, a second pointer, a cast, and
// reading the field at each use.
//
// As SAnimator2's, for an animal that doesn't wade: it finds the clip and the node itself.
void BoarAnimator::setMovementVelocityFromAnimation()
{
    EVec3 trans;
    EACTrack track;
    f32 *velocity;
    u32 flag;
    if (mWalkRunStyle == 3) {
        velocity = &mClipVelocity[5];
        flag = 4;
    } else if (mWalkRunStyle == 4) {
        velocity = &mClipVelocity[6];
        flag = 8;
    } else if (mWalkRunStyle == 1 || mWalkRunStyle == 9 || mWalkRunStyle == 2) {
        velocity = &mClipVelocity[1];
        flag = 2;
    } else {
        velocity = &mClipVelocity[0];
        flag = 1;
    }
    if (!(mMeasuredClips & flag)) {
        const AnimRef *ref;
        bool scaled;
        getWalkRunSkillIDInline(ref, scaled);
        ERAnim *anim = (ERAnim *)_animman.AddRef(ref->mId, 0, 0);
        if (anim) {
            f32 duration = getAnimDuration(anim);
            duration = duration * ((f32)(anim->field_0x18 - 2) / (f32)(anim->field_0x18 - 1));
            if (0.0f != duration) {
                track.mAnim = anim;
                mESim->mAnimController.CreateStreams(&track);
                EACTrackNodeStreams *streams = track.mStreams;
                EAnimNodeDataPos *node = &anim->mNodes[0];
                for (int i = 0; i < 1; i++) {
                    node++;
                    streams++;
                }
                int index = node->field_0xc;
                if (index != 0) {
                    if (index > 0)
                        trans = *(EVec3 *)&anim->field_0x50[index];
                    else
                        trans = streams->field_0x8->GetFrame(anim->field_0x18 - 2);
                    f32 distance = trans.y;
                    if (distance > kMinWalkAnimDistance) {
                        distance *= 16.0f;
                        *velocity = distance / duration;
                    }
                }
                mESim->mAnimController.DestroyStreams(&track);
            } else {
                _animman.DelRef(anim, 1);
                track.mAnim = 0;
            }
            mMeasuredClips |= flag;
        }
    }
}
#endif
