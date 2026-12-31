#include "game/animation/AdultSimAnimator.h"

#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/manager/EAnimManager.h"
#include "game/animation/SAnimator2Inlines.h"
#include "game/animation/TweakTools.h"
#include "game/level/EIStaticModel.h"

// A grown-up Sim's bones, and the pairs that change sides in a mirrored clip.
int AdultSimAnimator::Initialize(cXPerson *person)
{
    mAwareness = new AwarenessManager;
    InitializeInline(person);
    mESim->mAnimController.SetRootTransBone(1);
    mESim->mAnimController.SetRootRotBone(1);
    SetBoneIndex(0, 0x35);
    SetBoneIndex(1, 0x2d);
    SetBoneIndex(2, 0x10);
    SetBoneIndex(3, 0x2);
    SetBoneIndex(4, 0xc);
    SetBoneIndex(0xb, 0xa);
    SetBoneIndex(0xa, 0x6);
    for (u32 i = 0; i < 4; i++) {
        mIKData[i] = new IKData;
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
    mESim->mAnimController.AddMirrorBonePair(0x2, 0x2);
    mESim->mAnimController.AddMirrorBonePair(0x3, 0x3);
    mESim->mAnimController.AddMirrorBonePair(0xc, 0xc);
    mESim->mAnimController.AddMirrorBonePair(0xd, 0xd);
    mESim->mAnimController.AddMirrorBonePair(0xe, 0xe);
    mESim->mAnimController.AddMirrorBonePair(0xf, 0xf);
    mESim->mAnimController.AddMirrorBonePair(0x10, 0x10);
    mESim->mAnimController.AddMirrorBonePair(0x4, 0x8);
    mESim->mAnimController.AddMirrorBonePair(0x5, 0x9);
    mESim->mAnimController.AddMirrorBonePair(0x6, 0xa);
    mESim->mAnimController.AddMirrorBonePair(0x7, 0xb);
    mESim->mAnimController.AddMirrorBonePair(0x27, 0x2f);
    mESim->mAnimController.AddMirrorBonePair(0x28, 0x30);
    mESim->mAnimController.AddMirrorBonePair(0x29, 0x31);
    mESim->mAnimController.AddMirrorBonePair(0x2a, 0x32);
    mESim->mAnimController.AddMirrorBonePair(0x2b, 0x33);
    mAwareness->Init(this, &mESim->mAnimController);
    return 1;
}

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

// Wii: ObjectSlot::GetObjectID; through it the id is read twice.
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

// As AptAux.cpp's: a point times a matrix, leaving out the third row for a point without depth.
static inline EVec3 TransformFlat(const EVec3 &v, const EMat4 &mat)
{
    f32 x = v.x * mat.m[0][0] + v.y * mat.m[1][0];
    f32 y = v.x * mat.m[0][1] + v.y * mat.m[1][1];
    f32 z = v.x * mat.m[0][2] + v.y * mat.m[1][2];
    if (v.z != 0.0f) {
        x += v.z * mat.m[2][0];
        y += v.z * mat.m[2][1];
        z += v.z * mat.m[2][2];
    }
    return EVec3(x + mat.m[3][0], y + mat.m[3][1], z + mat.m[3][2]);
}

void Transform(EVec4 &result, const EMat4 &matrix, const EVec4 &v); // 0x3DB168

// Wii: EVec4 * EMat4. The result goes in through operator[], which keeps its address in a register.
static inline EVec4 Project(const EVec4 &v, const EMat4 &mat)
{
    EVec4 result;
    Transform(*(EVec4 *)&result[0], mat, v);
    return result;
}

// Blurs the parts of an undressed Sim that mustn't be seen: finds the chest, the hips and two
// more bones on the screen, and gives the renderer a rectangle for each. Person data 11 says which:
// 1 the hips, 2 the chest, 4 behind, 8 and 16 one of the last two bones each. A naked Sim (outfit 1)
// gets the first, and the second as well if a woman; one that isn't an adult gets one for the
// whole body. The last argument tells the renderer that it is night.
void AdultSimAnimator::DrawCensor(ERC *erc)
{
    if (mESim->HasQueuedOperation() || !field_0x228)
        return;
    E3DWindow *window = (E3DWindow *)EWindow::m_pCurrent3DWindow;
    if (!window)
        return;
    EMat4 mat;
    mESim->mAnimController.CalcNodeOrient(14, mat);
    EVec3 chest;
    EVec3 chestPos;
    chestPos = TransformFlat(EVec3(0.0f, 0.1f, 0.0f), mat);
    if (!window->TransformToScreen(chestPos, chest, s_censor_rect_Z_offset))
        return;
    mESim->mAnimController.CalcNodeOrient(3, mat);
    EVec3 hips;
    EVec3 hipsPos;
    hipsPos = TransformFlat(EVec3(-0.1f, 0.05f, 0.0f), mat);
    if (!window->TransformToScreen(hipsPos, hips, s_censor_rect_Z_offset))
        return;
    mESim->mAnimController.CalcNodeOrient(43, mat);
    EVec3 left;
    EVec3 leftPos;
    leftPos = TransformFlat(EVec3(0.0f, 0.1f, 0.0f), mat);
    if (!window->TransformToScreen(leftPos, left, s_censor_rect_Z_offset))
        return;
    mESim->mAnimController.CalcNodeOrient(51, mat);
    EVec3 right;
    EVec3 rightPos;
    rightPos = TransformFlat(EVec3(0.0f, 0.1f, 0.0f), mat);
    if (!window->TransformToScreen(rightPos, right, s_censor_rect_Z_offset))
        return;
    EVec3 middle = (chestPos + hipsPos) * 0.5f;
    EVec4 clip = Project(middle, window->mLookAtProjection);
    f32 scale = 1.0f / clip.w;
    scale *= window->mWindowViewport.mScale[1] * 1.1f;
    if (scale < 0.0f)
        scale = -scale;
    f32 depth = chest.z;
    if (hips.z < depth)
        depth = hips.z;
    EVec3 centre;
    EVec3 low;
    EVec3 high;
    bool night = gSimulator->GetTimeOfDay() == 2;
    low.z = depth;
    high.z = depth;
    int flags = mPerson->GetPersonData(11);
    if (mPerson->GetPersonData(2) == 1) {
        if (mPerson->IsFemale())
            flags |= 2;
        flags |= 1;
    }
    if ((flags & 7) && !mPerson->IsAdult()) {
        centre = 0.83f * hips + (1.0f - 0.83f) * chest;
        f32 w = 0.67f * scale;
        f32 h = 0.83f * scale;
        low.x = centre.x - w;
        high.x = centre.x + w;
        low.y = centre.y - h;
        high.y = centre.y + h;
        _pGfx->SetCensorRect(low, high, night);
    } else {
        if (flags & 1) {
            centre = 0.95f * hips + (1.0f - 0.95f) * chest;
            f32 w = 0.39f * scale;
            f32 h = 0.35999998f * scale;
            low.x = centre.x - w;
            high.x = centre.x + w;
            low.y = centre.y - h;
            high.y = centre.y + h;
            _pGfx->SetCensorRect(low, high, night);
        }
        if (flags & 2) {
            centre = 0.2f * hips + (1.0f - 0.2f) * chest;
            f32 w = 0.41f * scale;
            f32 h = 0.34f * scale;
            low.x = centre.x - w;
            high.x = centre.x + w;
            low.y = centre.y - h;
            high.y = centre.y + h;
            _pGfx->SetCensorRect(low, high, night);
        }
        if (flags & 4) {
            centre = 1.2f * hips + (1.0f - 1.2f) * chest;
            f32 w = 0.67f * scale;
            low.x = centre.x - w;
            high.x = centre.x + w;
            low.y = centre.y - w;
            high.y = centre.y + w;
            _pGfx->SetCensorRect(low, high, night);
        }
        if (flags & 8) {
            f32 size = 0.37f;
            centre = right;
            size *= scale;
            low.x = centre.x - size;
            high.x = centre.x + size;
            low.y = centre.y - size;
            high.y = centre.y + size;
            high.z = centre.z;
            low.z = centre.z;
            _pGfx->SetCensorRect(low, high, night);
        }
        if (flags & 0x10) {
            f32 size = 0.37f;
            centre = left;
            size *= scale;
            low.x = centre.x - size;
            high.x = centre.x + size;
            low.y = centre.y - size;
            high.y = centre.y + size;
            high.z = centre.z;
            low.z = centre.z;
            _pGfx->SetCensorRect(low, high, night);
        }
    }
    _pGfx->DrawCensorRects(erc);
    window->Select(erc);
}
