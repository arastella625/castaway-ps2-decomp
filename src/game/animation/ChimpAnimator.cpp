#include "game/animation/ChimpAnimator.h"

#include "base/core/EVec3Decomp.h"
#include "engine/resource/ERAnim.h"
#include "game/animation/SAnimator2Inlines.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core2/cXPerson.h"

// Wii: a function (0x121898 here), inlined in this file on PS2.
inline AwarenessManager::AwarenessManager()
{
    Construct();
}

// The chimp's bones, and the pairs that change sides in a mirrored clip.
int ChimpAnimator::Initialize(cXPerson *person)
{
    mAwareness = new AwarenessManager;
    InitializeInline(person);
    mESim->mAnimController.SetRootTransBone(1);
    mESim->mAnimController.SetRootRotBone(1);
    SetBoneIndex(0, 0x32);
    SetBoneIndex(1, 0x13);
    SetBoneIndex(2, 0x1b);
    SetBoneIndex(3, 0xc);
    SetBoneIndex(4, 0xd);
    SetBoneIndex(0xb, 0xa);
    SetBoneIndex(0xa, 0x5);
    for (u32 i = 0; i < 4; i++) {
        mIKData[i] = new IKDataChimp;
        if (i == 0 || i == 2)
            mIKData[i]->SetIsArm(true);
        if (i <= 1)
            mIKData[i]->SetIsLeft(true);
        else
            mIKData[i]->SetIsLeft(false);
    }
    for (u32 i = 0; i < 4; i++) {
        u32 root;
        u32 hinge;
        u32 end;
        GetAllIKBoneIndices((eIKBones)i, root, hinge, end);
        mIKData[i]->Init(root, hinge, end);
    }
    mESim->mAnimController.SetMirrorAxis(0);
    mESim->mAnimController.AddMirrorBonePair(0x1, 0x1);
    mESim->mAnimController.AddMirrorBonePair(0x27, 0x27);
    mESim->mAnimController.AddMirrorBonePair(0xc, 0xc);
    mESim->mAnimController.AddMirrorBonePair(0xd, 0xd);
    mESim->mAnimController.AddMirrorBonePair(0xe, 0xe);
    mESim->mAnimController.AddMirrorBonePair(0x19, 0x19);
    mESim->mAnimController.AddMirrorBonePair(0x1a, 0x1a);
    mESim->mAnimController.AddMirrorBonePair(0x1b, 0x1b);
    mESim->mAnimController.AddMirrorBonePair(0x2, 0x7);
    mESim->mAnimController.AddMirrorBonePair(0x3, 0x8);
    mESim->mAnimController.AddMirrorBonePair(0x4, 0x9);
    mESim->mAnimController.AddMirrorBonePair(0x5, 0xa);
    mESim->mAnimController.AddMirrorBonePair(0x6, 0xb);
    mESim->mAnimController.AddMirrorBonePair(0xf, 0x2e);
    mESim->mAnimController.AddMirrorBonePair(0x10, 0x2f);
    mESim->mAnimController.AddMirrorBonePair(0x11, 0x30);
    mESim->mAnimController.AddMirrorBonePair(0x12, 0x31);
    mESim->mAnimController.AddMirrorBonePair(0x13, 0x32);
    mESim->mAnimController.AddMirrorBonePair(0x14, 0x33);
    mESim->mAnimController.AddMirrorBonePair(0x15, 0x34);
    mESim->mAnimController.AddMirrorBonePair(0x16, 0x35);
    mESim->mAnimController.AddMirrorBonePair(0x17, 0x36);
    mESim->mAnimController.AddMirrorBonePair(0x18, 0x37);
    mAwareness->Init(this, &mESim->mAnimController);
    return 1;
}

void ChimpAnimator::DrawCensor(ERC *erc)
{
}

f32 ChimpAnimator::GetMinWalkTurnRadius() const
{
    return 0.12125f;
}

bool ChimpAnimator::IsSmoothRouteEnabled()
{
    return false;
}

void ChimpAnimator::handleMoodAnimations()
{
}

// The chimp's route speed for each walk/run style, in sixteenths of a tile per second: walk 16
// (1 tile a second), run 72 (4.5 tiles), sidestep 24. Styles 3 and 4 use the clip speeds.
f32 ChimpAnimator::GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style)
{
    f32 velocity = 16.0f;
    switch (style) {
    case 0:
    case 8:
        velocity = 16.0f;
        break;
    case 3:
        velocity = mClipVelocity[5];
        break;
    case 4:
        velocity = mClipVelocity[6];
        break;
    case 1:
    case 2:
    case 9:
        velocity = 72.0f;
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

// The facing, kept in (-pi, pi].
void ChimpAnimator::UpdateSimDirection(f32 direction)
{
    mRealDir = direction;
    while (mRealDir > 3.14159265f)
        mRealDir -= 6.2831853f;
    while (mRealDir <= -3.14159265f)
        mRealDir += 6.2831853f;
}

f32 ChimpAnimator::GetWalkToRunDistance()
{
    return 8.0f;
}

f32 ChimpAnimator::GetRunToWalkDistance()
{
    return 64.0f;
}

// Three bone indices per IK chain (0 to 3). The Wii calls SAnimator2's version first, which
// clears them; PS2 has the three stores inline.
void ChimpAnimator::GetAllIKBoneIndices(SAnimator2::eIKBones bones, u32 &a, u32 &b, u32 &c)
{
    a = 0;
    b = 0;
    c = 0;
    switch (bones) {
    case 0:
        a = 0x10;
        b = 0x11;
        c = 0x12;
        break;
    case 1:
        a = 0x2;
        b = 0x3;
        c = 0x4;
        break;
    case 2:
        a = 0x2f;
        b = 0x30;
        c = 0x31;
        break;
    case 3:
        a = 0x7;
        b = 0x8;
        c = 0x9;
        break;
    }
}

void ChimpAnimator::lockCarryArmNodes(f32 *weights, int a)
{
    CountBlendNodes();
    GetAnimController()->SetTrackBlendFactors((eTrackFlags)a, weights);
}

void ChimpAnimator::lockCarryArmNodes(f32 *weights, EACTrack *track)
{
    CountBlendNodes();
    GetAnimController()->SetTrackBlendFactors(track, weights);
}

ChimpAnimator::~ChimpAnimator()
{
    for (u32 i = 0; i < 4; i++) {
        if (mIKData[i]) {
            delete mIKData[i];
            mIKData[i] = 0;
        }
    }
}

void ChimpAnimator::Update()
{
    UpdateInline();
}

// One of the sitting clips, 0x3d to 0x41, plays on the main track.
bool ChimpAnimator::IsCurrentlySitting()
{
    if (!(GetAnimController()->ExecutingFlags() & 0x21))
        return false;
    u32 id = GetAnimController()->GetMainTrack()->mAnim->GetResId();
    const AnimRef *ref;
    bool mirrored;
    for (u32 i = 0x3d; i < 0x41; i++) {
        GetStdAnimRef(mPerson, (StdAnimIdx)i, ref, mirrored);
        if (id == ref->mId)
            return true;
    }
    GetStdAnimRef(mPerson, (StdAnimIdx)0x41, ref, mirrored);
    return id == ref->mId;
}

// The clip for sitting down, 0x41, or one of four sitting idles.
StdAnimIdx ChimpAnimator::SelectRandomIdleSit(bool stood)
{
    int index;
    if (stood) {
        index = 0x41;
    } else {
        int pick = rand() % 4;
        index = pick + 0x3d;
    }
    return (StdAnimIdx)index;
}

// The clip for standing up, 0x42, or one of three standing idles.
StdAnimIdx ChimpAnimator::SelectRandomIdleStand(bool sat)
{
    int index;
    if (sat)
        index = 0x42;
    else
        index = rand() % 3 + 0x3a;
    return (StdAnimIdx)index;
}

// Sits down after 4 idles, unless its action is about a person, and stands up after 5.
StdAnimIdx ChimpAnimator::selectRandomIdle()
{
    StdAnimIdx index;
    int sitting = IsCurrentlySitting();
    if (mSitting != sitting)
        mSitting = sitting;
    cXObject *icon = mPerson->GetCurrentAction()->GetIconObject();
    cXPerson *person = 0;
    if (icon)
        person = icon->GetPerson();
    if (mSitting) {
        if (mIdleCount > 4 || person) {
            mIdleCount = 0;
            index = SelectRandomIdleStand(true);
            mSitting = 0;
        } else {
            index = SelectRandomIdleSit(false);
        }
    } else if (mIdleCount > 3 && !person) {
        mIdleCount = 0;
        index = SelectRandomIdleSit(true);
        mSitting = 1;
    } else {
        index = SelectRandomIdleStand(false);
    }
    mIdleCount++;
    return index;
}

// Whether the clip for standing up plays, and whether it has finished.
inline bool ChimpAnimator::IsInSitToStandTransitionInline(bool &done)
{
    done = false;
    EACTrack *track = GetAnimController()->GetMainTrack();
    if (track) {
        const AnimRef *ref;
        bool mirrored;
        u32 id = track->mAnim->GetResId();
        GetStdAnimRef(mPerson, (StdAnimIdx)0x42, ref, mirrored);
        if (ref->mId == id) {
            done = GetAnimController()->IsTrackAnimComplete((eTrackFlags)0x21);
            return true;
        }
    }
    return false;
}

bool ChimpAnimator::IsInSitToStandTransition(bool &done)
{
    done = false;
    EACTrack *track = GetAnimController()->GetMainTrack();
    const AnimRef *ref;
    bool mirrored;
    u32 id;
    if (!track
        || (id = track->mAnim->GetResId(),
            GetStdAnimRef(mPerson, (StdAnimIdx)0x42, ref, mirrored), ref->mId != id))
        return false;
    done = GetAnimController()->IsTrackAnimComplete((eTrackFlags)0x21);
    return true;
}

// A sitting chimp stands up first; 2 means try again.
long ChimpAnimator::TryAnimate(StackElem *elem, const AnimateNewParam *param)
{
    if (IsCurrentlySitting()) {
        const AnimRef *ref;
        bool mirrored;
        GetStdAnimRef(mPerson, (StdAnimIdx)0x42, ref, mirrored);
        mESim->mAnimController.SetTrackAnim((eTrackFlags)1, ref->mId, -1, 0.3f, 0);
        return 2;
    }
    bool done;
    if (IsInSitToStandTransition(done) && !done)
        return 2;
    return SAnimator2::TryAnimate(elem, param);
}

bool ChimpAnimator::IsPlayingSittingAnim()
{
    bool done;
    if (IsInSitToStandTransitionInline(done))
        return (int)done == 0;
    return IsCurrentlySitting();
}

void ChimpAnimator::handleSitToIdleAnimation()
{
    if (IsCurrentlySitting()) {
        const AnimRef *ref;
        bool mirrored;
        GetStdAnimRef(mPerson, (StdAnimIdx)0x42, ref, mirrored);
        mESim->mAnimController.SetTrackAnim((eTrackFlags)1, ref->mId, -1, 0.3f, 0);
    }
}

// Moves a hand's or a foot's target by how uneven the ground is under it. An animal on all
// fours leans both ways: sideways by the left and right heights, and front to back.
void ChimpAnimator::AdjustIKTargetHeight(IKData *data, EMat4 &mat)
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
long ChimpAnimator::CarryBehavior(const AnimateNewParam *param, s16 anim, const AnimRef *&ref, StackElem *elem)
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
int ChimpAnimator::rotateAnimation(f32 time, f32 desired, f32 delta)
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
f32 ChimpAnimator::GetZRotation()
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

// As SAnimator2's, for an animal that doesn't wade: it finds the clip and the node itself.
void ChimpAnimator::setMovementVelocityFromAnimation()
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
                // Straight from the member: through operator[] GCC works out where the loop leaves it.
                EAnimNodeDataPos *node = anim->mNodes.mData;
                EACTrackNodeStreams *streams = track.mStreams;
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
