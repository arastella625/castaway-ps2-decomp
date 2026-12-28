#include "game/animation/AdultSimAnimator.h"

#include "engine/manager/EAnimManager.h"
#include "game/animation/SAnimator2Inlines.h"
#include "game/animation/TweakTools.h"
#include "game/level/EIStaticModel.h"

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

void AdultSimAnimator::lockCarryArmNodes(f32 *weights, int a)
{
    CountBlendNodes();
    GetAnimController()->SetTrackBlendFactors((eTrackFlags)a, weights);
}

void AdultSimAnimator::lockHandsUpCarryNodes()
{
    CountBlendNodes();
    GetAnimController()->SetTrackBlendFactors((eTrackFlags)0x800, s_DualArmCarryIndexArray);
}

#ifdef NON_MATCHING
// Every word of these three matches, but they need EAnimController's
// SetTrackBlendFactors(EACTrack *, f32 *), 0x403E60, which the class doesn't declare yet. The
// third also needs StopTrack at 0x3F12D0; symbols.txt still has that name on 0x3EDAE0.
void AdultSimAnimator::lockCarryArmNodes(f32 *weights, EACTrack *track)
{
    CountBlendNodes();
    GetAnimController()->SetTrackBlendFactors(track, weights);
}

void AdultSimAnimator::SetFXNodeArrayBlendFactor(EACTrack *track)
{
    GetAnimController()->SetTrackBlendFactors(track, s_FXNodeIndexArray);
}

// Holds the head the way the Sim feels: one of two clips on the head alone, stopped at its first
// frame, stronger the further the mood is from the middle.
void AdultSimAnimator::handleMoodAnimations()
{
    int clip = 0x6ee972f7;
    f32 mood = GetMotiveMag(mESim->mPerson->GetMotive(3)) * 2.0f - 1.0f;
    if (mood < 0.0f) {
        mood = -mood;
        clip = 0xf4e342db;
    }
    if (clip != mMoodClip) {
        mMoodClip = clip;
        mESim->mAnimController.StopTrack((eTrackFlags)0x2000);
        if (clip) {
            EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)0x2000, clip, -1, -1.0f, 0);
            mESim->mAnimController.SetTrackPos(track, 0.0f, true);
            mESim->mAnimController.SetTrackSpeed(track, 0.0f);
            CountBlendNodes();
            mESim->mAnimController.SetTrackBlendFactors(track, s_HeadIndexArray);
        }
    }
    if (mESim->mAnimController.IsTrackValid((eTrackFlags)0x2000))
        mESim->mAnimController.SetTrackIntensity((eTrackFlags)0x2000, mood);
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

// Starts the clip for something held in one hand, or overhead, or fades it out when there is
// none. 2 while the clip loads.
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

#ifdef NON_MATCHING
// Every word matches, but it needs EAnimController's SetTrackBlendFactors(EACTrack *, f32 *),
// 0x403E60, which the class doesn't declare yet.
// Now and then lays one of five idle clips over the upper body of a Sim that stands about. The
// chances are the tweak values' and add up; with full hands the second clip is left out.
void AdultSimAnimator::selectIdleOverlay()
{
    if (mAnimFlags & 0x2000)
        return;
    if (mAnimState == 0x10)
        return;
    if (shouldUseLowMotiveIdle())
        return;
    if (mLocomotionState == 1)
        return;
    if (mAnimFlags & 0x4000000)
        return;
    const AnimRef *ref;
    if (mIdleFlags & 1) {
        bool mirrored;
        GetStdAnimRef(mPerson, (StdAnimIdx)mIdleOverlay, ref, mirrored);
        if (!_animman.GetRef(ref->mId))
            return;
        mIdleOverlay = 0;
        mIdleFlags &= ~1;
    } else {
        if (mAnimFlags & 0x1000)
            return;
        if (rand() % 100 >= MiscTweakTool::kIdleOverlayChance)
            return;
        mAnimFlags |= 0x1000;
        int index = 0x13;
        int chances[5];
        chances[0] = MiscTweakTool::kIdleOverlayOneChance;
        if (mPerson->IsCarrying() == true || (mAnimFlags & 0x800) || mAwareness->IsAutoCarryActive())
            chances[1] = chances[0];
        else
            chances[1] = chances[0] + MiscTweakTool::kIdleOverlayTwoChance;
        chances[2] = chances[1] + MiscTweakTool::kIdleOverlayThreeChance;
        chances[3] = chances[2] + MiscTweakTool::kIdleOverlayFourChance;
        chances[4] = chances[3] + MiscTweakTool::kIdleOverlayFiveChance;
        int roll = rand() % chances[4];
        u32 i;
        for (i = 0; (int)i < 5; i++) {
            if (roll <= chances[i])
                break;
        }
        switch (i) {
        case 0:
            index = 0x13;
            break;
        case 1:
            index = 0x18;
            break;
        case 2:
            index = 0x19;
            break;
        case 3:
            index = 0x47;
            break;
        case 4:
            index = 0x48;
            break;
        }
        bool mirrored;
        GetStdAnimRef(mPerson, (StdAnimIdx)index, ref, mirrored);
        if (_animman.GetRef(ref->mId)) {
            _animman.AddRef(ref->mId, 0, 0);
        } else {
            _animman.AddRefAsync(ref->mId);
            mIdleOverlay = index;
            mIdleFlags |= 1;
            return;
        }
    }
    EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)0x100, ref->mId, -1, -1.0f, 0);
    _animman.DelRef(ref->mId, 1);
    f32 blend = BlendingTweakTool::kDefaultBlendTime;
    if (track) {
        mESim->mAnimController.SetTrackIntensity(track, 0.0001f, true);
        mESim->mAnimController.SetTrackBlendFactors(track, s_UpperBodyIndexArray);
        mESim->mAnimController.SetTrackBlendSmooth(track, 1.0f, blend, 0.01f);
        track->field_0x11 = 1;
    }
}
#endif

// Wii: LoadCarryAsync and CheckPendingCarryAnimation. Clip 0x26 is the arm that holds something.
inline void AdultSimAnimator::LoadCarryAsync()
{
    const AnimRef *ref;
    bool mirrored;
    GetStdAnimRef(mPerson, (StdAnimIdx)0x26, ref, mirrored);
    if (!_animman.GetRef(ref->mId)) {
        _animman.AddRefAsync(ref->mId);
        mIdleFlags |= 2;
    } else {
        _animman.AddRef(ref->mId, 0, 0);
    }
}

inline bool AdultSimAnimator::CheckPendingCarryAnimation(const AnimRef *&ref, bool &mirrored)
{
    GetStdAnimRef(mPerson, (StdAnimIdx)0x26, ref, mirrored);
    if (_animman.GetRef(ref->mId)) {
        mIdleFlags &= ~2;
        return true;
    }
    return false;
}

#ifdef NON_MATCHING
// Every word matches, but it needs EAnimController's SuspendTrack(EACTrack *), 0x403448, which
// the class doesn't declare yet. Wii: ObjectSlot::GetObjectID; through it the id is read twice.
static inline s16 GetSlotID(const ObjectSlot *slot)
{
    return slot->mObjectID;
}

// Remembers the object in the Sim's hands, and raises the arm for it unless a clip already does.
void AdultSimAnimator::startCarry()
{
    ObjectModule *module = GetObjectModule();
    int id = field_0x210 = GetSlotID(mPerson->GetObjectSlotOutOfLine(0));
    if (id) {
        cXObject *object = module->GetObjectFromID(id);
        if (object->GetISimInstance())
            ((EIStaticModel *)object->GetISimInstance())->mInterestFade = 0;
    }
    if (!mESim->mAnimController.IsTrackValid((eTrackFlags)0x800)) {
        if (!(mIdleFlags & 2))
            LoadCarryAsync();
        const AnimRef *ref;
        bool mirrored;
        if (CheckPendingCarryAnimation(ref, mirrored)) {
            mAnimFlags |= 0x800;
            EACTrack *track = mESim->mAnimController.SetTrackAnim((eTrackFlags)0x800, ref->mId, -1, -1.0f, 0);
            _animman.DelRef(ref->mId, 1);
            mESim->mAnimController.SetTrackIntensity(track, 1.0f, true);
            mESim->mAnimController.SetTrackSpeed(track, mPlayRate);
            lockCarryArmNodes(s_RightArmCarryIndexArray, track);
            if (mAnimFlags & 0x400)
                mESim->mAnimController.SuspendTrack(track);
        }
    }
}
#endif
