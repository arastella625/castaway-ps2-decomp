#include "game/level/EMidLotInstance.h"
#include "common/EGlobal.h"
#include "common/EQuat.h"
#include "common/EVec3Length.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/manager/EModelManager.h"
#include "game/animation/SAnimator2.h"
#include "game/level/EIStaticModel.h"
#include "game/level/ELightGrid.h"
#include "game/level/ERLevel.h"
#include "base/core/ENodeList.h"
#include "engine/resource/ERAnim.h"
#include "game/animation/EffectsAttachment.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/SoundPlayer.h"

const EBound3 *EMidLotInstance::GetBounds() const
{
    return &mBounds;
}

void EMidLotInstance::GetBoundSphere(EBoundSphere &sphere)
{
    sphere = mData.mBoundSphere;
}

InstanceData *EMidLotInstance::GetInstanceData()
{
    return &mData;
}

int EMidLotInstance::GetInstanceFlags()
{
    return mInstanceFlags;
}

void EMidLotInstance::FreezeAnimation()
{
    mAnimationFrozen = 1;
}

// The model's own scale, 1 without a model. Wii reads it at +0x70.
static inline f32 GetModelScale(const ERModel *model)
{
    return model ? *(const f32 *)((const u8 *)model + 0x98) : 1.0f;
}

// Wii: ANGLE_DTOR. The game's constant is one step above pi / 180 as a float, which is what
// the rounded reciprocal gives.
const f32 kDegreesToRadians = 3.14159265f * (1.0f / 180.0f);

// Wii: __ml__5EVec3CFf.
static inline EVec3 Scaled(const EVec3 &v, f32 scale)
{
    return EVec3(v.x * scale, v.y * scale, v.z * scale);
}

// Types 6 to 8 and 14 to 18 are packed into the cookie's low byte, with a subtype and a
// number above them. The other types keep what the constructor was given.
void EMidLotInstance::MagicCookieInit(u32 cookie)
{
    switch (mObjectType) {
    case 6:
    case 7:
    case 8:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        break;
    default:
        mObjectType = cookie & 0xff;
        mObjectSubType = (cookie & 0xff00) >> 8;
        mObjectNumber = cookie >> 16;
        break;
    }
}

void EMidLotInstance::Init()
{
    MagicCookieInit(mObject->mMagicCookie);
    mData.mModelID = mObject->mModelID;
    mFade = 1.0f;
    mObject->mRotation = Scaled(mObject->mRotation, kDegreesToRadians);
    EQuat quat;
    quat.SetEuler(mObject->mRotation.x, mObject->mRotation.y, mObject->mRotation.z);
    quat.ToMat4(mMatrix);
    mMatrix.PreScale(mObject->mScale);
    mMatrix.PostTranslate(mObject->mPosition);
    mTranslation.Id();
    mTranslation.PostTranslate(mObject->mPosition);
    SetupModel();
    SetupCharacter();
    SetupAnimation();
}

void EMidLotInstance::SetupModel()
{
    if (mData.mModelID) {
        mData.mModel = (ERModel *)_modelman.AddRef(mData.mModelID, 0, 0);
        if (mData.mModel == 0)
            return;
        BuildDigests();
    }
    SetupBounds();
    if (mObject->mCharacterID == 0)
        mMatrix.PreScale(GetModelScale(mData.mModel));
    if (mData.mModel->HasModifiableColor())
        mData.mModifiableColor = 0;
}

void EMidLotInstance::SetupCharacter()
{
    if (mObject->mCharacterID) {
        mAnim.Controller()->Init(mObject->mCharacterID, (eAnimatedObjectType)1, 0);
        mAnim.SetModelScaler(mData.mModel->mScale);
    }
}

void EMidLotInstance::SetupAnimation()
{
    mAnim.Controller()->SetTrackAnim((eTrackFlags)1, mObject->mAnimID, -1, -1.0f, 0);
    mAnim.Controller()->Enable(true, mMatrix);
    if (mData.mModel)
        mAnim.SetModelScaler(mData.mModel->mScale);
    mLastNoteTime = 0;
}

void EMidLotInstance::Update()
{
    if (mObject->mCharacterID && !mAnimationFrozen) {
        mAnim.Controller()->Update(0, 0, EVec3(1.0f));
        ProcessAnimationNotes();
    }
    LightingCalculation();
}

int EMidLotInstance::VisibilityTest(E3DWindow &window)
{
    if (mHidden == 1)
        return 1;
    return window.Test(mBounds);
}

void EMidLotInstance::SetupBounds()
{
    if (mData.mModel) {
        f32 scale = GetModelScale(mData.mModel);
        EMat4 mat(mMatrix);
        mat.PreScale(scale);
        mData.mModel->CalcOrientedBoundSphere(mat, mData.mBoundSphere);
        EBound3 bounds;
        bounds.mMin = bounds.mMax = EVec3(0.0f);
        bounds.Transform(mData.mModel->mBound, mat); // Wii: ERModel::CalcOrientedBoundBox
        mBounds = bounds;
    }
}

void EMidLotInstance::Deallocate()
{
    if (mData.mModel) {
        mData.mModel->DelRef();
        mData.mModel = 0;
    }
    for (int i = 0; i < mData.mNumDigests; i++)
        mData.mDigests[i].mShader->DelRef();
    mData.mNumDigests = 0;
    MainHeap()->Free(mData.mDigests);
    mData.mDigests = 0;
}

void EMidLotInstance::SafeDelete()
{
    Deallocate();
    delete this;
}

WallPostInstance::~WallPostInstance()
{
}

// BUG: subtype 4 sets style 3 and has no break, so the style ends as 0.
void BranchInstance::Init()
{
    EMidLotInstance::Init();
    switch (mObjectSubType) {
    case 1:
        mBranchStyle = 0;
        break;
    case 2:
        mBranchStyle = 1;
        break;
    case 3:
        mBranchStyle = 2;
        break;
    case 4:
        mBranchStyle = 3;
    default:
        mBranchStyle = 0;
        break;
    }
}

BranchInstance::~BranchInstance()
{
}

void BranchInstance::UpdateDrawRotation(EVec3 &rotation)
{
    EQuat quat;
    quat.SetEuler(rotation.x, -rotation.y, rotation.z);
    quat.ToMat4(mMatrix);
}

void BranchInstance::SetupCharacter()
{
    if (mObject->mCharacterID) {
        mAnim.Controller()->Init(mObject->mCharacterID, (eAnimatedObjectType)6, 0);
        mAnim.SetModelScaler(mData.mModel->mScale);
        RegisterBranchInstance();
    }
}

void BranchInstance::RegisterBranchInstance()
{
    if (mObject->mCharacterID)
        mAnim.Controller()->SetProceduralTrack((eTrackFlags)0x100, 0, TreeBranchManager::AnimateBranch, this);
}

void BranchInstance::SetLevel(ERLevel *level)
{
    mLevel = level;
}

void TreeInstance::Init()
{
    EMidLotInstance::Init();
}

void TreeInstance::SetupCharacter()
{
    if (mObject->mCharacterID) {
        mAnim.Controller()->Init(mObject->mCharacterID, (eAnimatedObjectType)6, 0);
        mAnim.SetModelScaler(mData.mModel->mScale);
        RegisterTreeInstance();
        int style;
        switch (mObjectSubType) {
        case 1:
            style = 0;
            break;
        case 2:
            style = 1;
            break;
        case 3:
            style = 2;
            break;
        case 4:
            style = 3;
            break;
        default:
            style = mBranchStyle;
            break;
        }
        RegisterBranchStyle(style);
    }
}

void TreeInstance::RegisterTreeInstance()
{
    if (mObject->mCharacterID)
        mAnim.Controller()->SetProceduralTrack((eTrackFlags)0x100, 0, TreeManager::AnimateTree, this);
}

f32 TreeInstance::GetLength() const
{
    return mObject->mScale.z;
}

f32 TreeInstance::GetArea() const
{
    return mObject->mScale.x * mObject->mScale.y;
}

// Kinds 0xa and 0x10 to 0x12 are effects, 5 is a sound.
void EMidLotInstance::HandleAnimationEvent(const EAnimNote &note, u32 volume)
{
    switch (note.mType) {
    case 5:
        HandleSoundEvent(note.mName.c_str(), volume);
        break;
    case 0xa:
    case 0x10:
    case 0x11:
    case 0x12:
        HandleEffectsEvent(note);
        break;
    }
}

void EMidLotInstance::HandleSoundEvent(const char *name, u32 volume)
{
    if (GetSoundPlayer())
        GetSoundPlayer()->PlayBySource(name, 0, volume, false);
}

Effects::EParticleObj *EMidLotInstance::FindMidLotParticleEffect(const REffectsAttachment *effect,
                                                                 NLIteratorPtrType *&position)
{
    while (position) {
        Effects::EParticleObj *particle = (Effects::EParticleObj *)position->mValue;
        if (particle->mAttachment == effect)
            return particle;
        position = position->mNext;
    }
    return 0;
}

void EMidLotInstance::BuildDigests()
{
    if (!mData.mModel)
        return;
    mData.mNumDigests = mData.mModel->GetShaderCount();
    if (mData.mNumDigests) {
        mData.mDigests = (Digest *)MainHeap()->MallocWrapper(mData.mNumDigests * sizeof(Digest), 0);
        Digest *digest = mData.mDigests;
        mMatsInDLs = mData.mModel->field_0x9c != 0;
        for (int i = 0; i < mData.mModel->mSubModels.GetCount(); i++) {
            ESubModel &sub = mData.mModel->mSubModels[i];
            for (int j = 0; j < sub.mShaders.GetCount(); j++) {
                ESubModelShader &shader = sub.mShaders[j];
                shader.field_0x20 = (EResource *)&sub;
                digest->mShader = (ERShader *)_shaderman.AddRef(shader.mShaderId, 0, 0);
                digest->mSortKey = sub.field_0xc;
                digest->field_0x2 = 0;
                digest->mDL = shader.mDL;
                digest->UpdateShaderFlags();
                digest++;
            }
        }
    }
    // Wii: !DontFrontPlaneFade(), !DontInterestFade() and !DontCull() of the model.
    mFrontPlaneFade = mData.mModel->mMdf.field_0x10 ^ 1;
    mInterestFade = mData.mModel->mMdf.field_0x14 ^ 1;
    field_0x10 = mData.mModel->mMdf.field_0x18 ^ 1;
}

// Wii: members of EAnimController, inlined on PS2.
static inline EACTrack *GetExecutingTrack(EAnimController *anim)
{
    return anim->mMainTrack >= 0 ? &anim->mTracks[anim->mMainTrack] : 0;
}

static inline bool AnyNodesHidden(const EAnimController *anim)
{
    return ((int)anim->pad_0x4 >> 3) & 1;
}

EMidLotInstance::~EMidLotInstance()
{
    mObject = 0;
    mLevel = 0;
    mParticles.DeleteAll();
}

// Plays the notes the animation passed since the last frame. A sound counts as 400 earlier.
void EMidLotInstance::ProcessAnimationNotes()
{
    EACTrack *track = GetExecutingTrack(mAnim.Controller());
    if (track) {
        ERAnim *anim = track->mAnim;
        if (anim) {
            f32 speed = 1.0f;
            if (GetSimulator()->GetMode() == 1)
                speed = GetSimulator()->GetSpeedMultiplier();
            u32 elapsed = (u32)(_dt * (speed * 1000.0f) * mAnim.Controller()->GetTrackSpeed((eTrackFlags)1));
            TArray<EAnimNote, TArrayERAnimAllocator> &notes = anim->mNotes;
            u32 count = notes.GetCount();
            u32 last = mLastNoteTime;
            u32 now = last + elapsed;
            u32 lead = 0;
            bool wrapped = false;
            if (now > anim->field_0x14) {
                wrapped = true;
                now %= anim->field_0x14;
            }
            for (u32 i = 0; i < count; i++) {
                if (notes[i].mType == 5)
                    lead = 400;
                u32 time = notes[i].field_0x0 - lead;
                bool play = false;
                if (!wrapped && time > last && time <= now)
                    play = true;
                else if (wrapped && (time > last || time <= now))
                    play = true;
                if (play)
                    HandleAnimationEvent(notes[i], 0);
            }
            mLastNoteTime = now;
        }
    }
}

void EMidLotInstance::HandleEffectsEvent(const EAnimNote &note)
{
    const REffectsAttachment *effect = (const REffectsAttachment *)g_effectsAttachmentMan.GetRef(note.mName.c_str());
    Effects::EParticleObj *particle = 0;
    NLIteratorPtrType *position = 0;
    if (effect) {
        position = mParticles.Head();
        particle = FindMidLotParticleEffect(effect, position);
    }
    switch (note.mType) {
    case 0x12:
        if (particle)
            mParticles.Delete(position);
        break;
    case 0xa:
    case 0x10:
    case 0x11:
        if (!particle) {
            Effects::EParticleObj *created = new Effects::EParticleObj;
            if (created->CreateEffects(mTranslation, 0.0f, EResourceManager::CalcId(note.mName.c_str(), true)))
                mParticles.AddTail(created);
            else
                delete created;
        }
        break;
    }
}

extern u32 _framecount; // 0x49FDB8

// Bit 3 of a digest's field_0x2 hides it: its node is hidden.
void EMidLotInstance::DoAnimation()
{
    if (mAnim.Controller()->GetNodeCount()) {
        mAnim.Controller()->Compute(mMatrix, _framecount);
        Digest *digest = mData.mDigests;
        int count = mData.mNumDigests;
        if (AnyNodesHidden(mAnim.Controller())) {
            EACNodeState *nodes = mAnim.Controller()->mStates.mNodes;
            while (count) {
                s16 flags = digest->field_0x2 & ~8;
                s16 node = digest->mSortKey;
                if (node != -1)
                    flags |= *(u16 *)((u8 *)nodes + node * 0x40 + 0x3c) & 8;
                digest->field_0x2 = flags;
                digest++;
                count--;
            }
        } else {
            while (count) {
                digest->field_0x2 &= ~8;
                digest++;
                count--;
            }
        }
    }
}

// Where the last node of the tree is, which is where its branches hang.
EVec3 TreeInstance::GetTreeTipPos()
{
    int count = mAnim.Controller()->GetNodeCount();
    if (count) {
        EMat4 mat;
        mAnim.Controller()->CalcNodeOrient(count - 1, mat);
        EVec3 &row = *(EVec3 *)mat.m[3];
        EVec3 pos(row);
        return pos;
    }
    return EVec3(0.0f);
}

// The outside's light where the instance stands, or the sky's own for a model whose shaders ask for
// it. As in EInstance::CalcLights, the point lights become directional ones; the Wii keeps them.
void EMidLotInstance::LightingCalculation()
{
    ELights &lights = mData.mLights;
    DigestGeomShaderPtr *digest = mData.mDigests;
    if (digest && (digest->mFlags & 0x200)) {
        lights = mLevel->mSkyLights;
        if (digest->mFlags & 0x20)
            mData.field_0x12c = mLevel->mSkyLights;
    } else {
        EVec3 pos(mData.mBoundSphere.mCenter);
        ELightGrid::RoomData &outside = mLevel->GetLightGrid()->GetRoomData(0);
        if (outside.mAmbient.mLight)
            lights.mAmbient = outside.mAmbient.mColor;
        else
            lights.mAmbient = EVec3(0.0f);
        lights.mNumDirectional = 0;
        for (int i = 0; i < outside.mNumDirectional; i++) {
            const ELightGrid::LightData &from = outside.mDirectional[i];
            ELights::Directional &to = lights.mDirectional[i];
            to.mColor = from.mColor;
            to.mDirection = from.mPos;
            lights.mNumDirectional++;
        }
        mLevel->GetLightsAtLocation(pos, 0, lights);
        int count = lights.mNumDirectional;
        for (int i = 0; i < lights.mNumPoints && count < 4; i++) {
            EVec3 offset = pos - lights.mPoints[i].mPosition;
            f32 length = Mag(offset);
            f32 scale = 1000000.0f;
            if (length > 0.000001f)
                scale = 1.0f / length;
            offset *= scale;
            f32 strength = lights.mPoints[i].mFalloff * scale;
            if (strength > 1.0f)
                strength = 1.0f;
            lights.mDirectional[count].mDirection = offset;
            strength *= strength;
            lights.mDirectional[count++].mColor = lights.mPoints[i].mColor * strength;
        }
        lights.mNumDirectional = count;
        lights.mNumPoints = 0;
    }
}
