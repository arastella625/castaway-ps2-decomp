#include "game/level/EIStaticModel.h"
#include "base/core/EBoundTreeNode.h"
#include "base/core/EStream.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/eastl.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/manager/EShaderManager.h"
#include "game/EHouse.h"
#include "game/animation/SAnimator2.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/ERLevelStream.h"

// The game has this out of line too (EIGameInstance.cpp), but EIStaticModel's destructor contains it.
inline EIGameInstance::~EIGameInstance()
{
}

// Out of line in EIGameInstance.cpp as well, but this constructor contains it.
inline EIGameInstance::EIGameInstance()
{
}

EIStaticModel::EIStaticModel()
{
    mData.mModelID = 0;
    mData.mBoundSphere = 0.0f;
    mData.mModel = 0;
    mData.mDigests = 0;
    mData.mNumDigests = 0;
    mData.mModifiableColor = 0;
    mData.field_0x30 = 0;
    mMatrix.Id();
    mOrient.Id();
    mInstanceFlags |= 0x200;
}

// A virtual of EBaseInstance: slot 6 of EIStaticModel's vtable at 0x4B3028 holds it. The name
// list's "Write" came from the Wii's neighbouring symbol.
void EIStaticModel::GetBoundSphere(EBoundSphere &sphere)
{
    sphere = mData.mBoundSphere;
}

void EIStaticModel::SetModel(u32 id, bool b, EInstance *parent, EAnimController *anim)
{
    mData.mModelID = id;
    mData.field_0x30 = b;
    SetPortalType(0);
    Setup(parent, anim);
}

// The model's own scale goes into the drawing matrix, not into the orientation kept for
// GetOrient.
void EIStaticModel::SetOrient(const EMat4 &orient)
{
    mOrient = orient;
    mMatrix = orient;
    f32 scale = mData.mModel ? mData.mModel->mScale : 1.0f;
    if (scale != 1.0f)
        mMatrix.PreScale(scale);
    SetupBounds();
}

bool EIStaticModel::HasModifiableColor()
{
    if (mData.mModel)
        return mData.mModel->HasModifiableColor();
    return false;
}

// Wii: ChangeShader. Every sub-model shader with the old id gets the new shader in its digest.
void EIStaticModel::ChangeShader(u32 oldShader, u32 newShader)
{
    if (mData.mModel) {
        Digest *digest = mData.mDigests;
        for (int i = 0; i < mData.mModel->mSubModels.GetCount(); i++) {
            ESubModel &sub = mData.mModel->mSubModels[i];
            for (int j = 0; j < sub.mShaders.GetCount(); j++) {
                if (sub.mShaders[j].mShaderId == oldShader) {
                    digest->mShader->DelRef();
                    digest->mShader = (ERShader *)_shaderman.AddRef(newShader, 0, 0);
                }
                digest++;
            }
        }
    }
}

void EIStaticModel::DeallocateModel()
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
    mData.mModifiableColor = 0;
}

void EIStaticModel::RebuildShaders()
{
    if (mData.mModel) {
        for (int i = 0; i < mData.mNumDigests; i++)
            mData.mDigests[i].mShader->DelRef();
        mData.mNumDigests = 0;
        MainHeap()->Free(mData.mDigests);
        mData.mDigests = 0;
        BuildDigests();
    }
}

// Wii: SetupModel, with DeallocateModel inlined on PS2. The name list has this address as
// DeallocateModel and 0x194A10 as SetupModel; the bodies say otherwise.
void EIStaticSubModel::SetupModel()
{
    DeallocateModelInline();
    mData.mModel = (ERModel *)_modelman.AddRef(mData.mModelID, 0, 0);
    BuildDigests();
}

// BUG?: the test lets an index equal to the count through (Wii too); BuildDigests then reads one
// sub-model past the end.
void EIStaticSubModel::RebuildShaders()
{
    for (int i = 0; i < mData.mNumDigests; i++)
        mData.mDigests[i].mShader->DelRef();
    mData.mNumDigests = 0;
    MainHeap()->Free(mData.mDigests);
    mData.mDigests = 0;
    if (mData.mModel && mSubModelIndex <= mData.mModel->mSubModels.GetCount())
        BuildDigests();
}

EStorable *EIStaticModel::New()
{
    return new EIStaticModel;
}

void EIStaticModel::Construct(EIStaticModel *object)
{
    new (object) EIStaticModel;
}

void EIStaticModel::Destruct(EIStaticModel *object)
{
    object->EIStaticModel::~EIStaticModel();
}

void EIStaticModel::SafeDelete()
{
    delete this;
}

const ETypeInfo *EIStaticModel::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EIStaticModel::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EIStaticModel::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EIStaticModel::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *EIStaticModel::operator new(unsigned int size)
{
    return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
}

void *EIStaticModel::operator new(unsigned int size, void *where)
{
    return where;
}

void EIStaticModel::GetPos(EVec3 &pos)
{
    pos = *(const EVec3 *)&mOrient.m[3];
}

InstanceData *EIStaticModel::GetInstanceData()
{
    return &mData;
}

void EIStaticModel::GetAnchorPos(EMat4 &mat, int index)
{
    mat = mMatrix;
}

EIStaticModel::~EIStaticModel()
{
    DeallocateModel();
}

void EIStaticModel::Write(EStream &stream)
{
    stream << mInstanceID << mLevel << mBoundNode << mInstanceFlags << mBounds;
    stream << mData.mModelID << mMatrix;
}

void EIStaticModel::Read(EStream &stream)
{
    EInstance::Read(stream);
    if (m_typeInfo.mNoName == 0)
        stream >> mData.mModelID >> mMatrix;
    Setup(0, 0);
}

int EIStaticModel::VisibilityTest(E3DWindow &window)
{
    return window.Test(*GetBounds());
}

void EIStaticModel::AnimOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry)
{
    ERShader *shader = (ERShader *)entry->field_0x30[1];
    data.ChangeShader(shader, ((EIStaticModel *)entry->mOwner)->GetModifiableColor());
    data.mRC->DisplayList((EDL *)entry->mPlayer);
}

void EIStaticModel::RealizeShaderTuning()
{
    RebuildShaders();
    if (mLevel)
        mLevel->RefreshRoomAssignment(this);
}

void EIStaticModel::ModifyColor(u32 color)
{
    mData.mModifiableColor = color;
}

u32 EIStaticModel::GetModifiableColor()
{
    return mData.mModifiableColor;
}

// A shader with bit 11 in its properties gets no digest: RegisterFloor puts it in the level's floor
// table instead, and instance flag 0x8000 says there is one.
void EIStaticModel::BuildDigests()
{
    mData.mNumDigests = mData.mModel->GetShaderCount();
    mInstanceFlags &= ~0x8000;
    if (mData.mNumDigests) {
        mData.mDigests = (Digest *)MainHeap()->MallocWrapper(mData.mNumDigests * sizeof(Digest), 0);
        Digest *digest = mData.mDigests;
        mMatsInDLs = mData.mModel->field_0x9c != 0;
        for (int i = 0; i < mData.mModel->mSubModels.GetCount(); i++) {
            ESubModel &sub = mData.mModel->mSubModels[i];
            for (int j = 0; j < sub.mShaders.GetCount(); j++) {
                ESubModelShader &shader = sub.mShaders[j];
                sub.mShaders[j].field_0x20 = (EResource *)&sub;
                digest->mShader = (ERShader *)_shaderman.AddRef(shader.mShaderId, 0, 0);
                digest->UpdateShaderFlags();
                if (digest->mFlags & 0x800) {
                    _shaderman.DelRef(shader.mShaderId, 1);
                    mData.mNumDigests--;
                    mInstanceFlags |= 0x8000;
                } else {
                    digest->mSortKey = sub.field_0xc;
                    digest->field_0x2 = 0;
                    digest->mDL = shader.mDL;
                    digest++;
                }
            }
        }
    }
    // Wii: DontFrontPlaneFade, DontInterestFade and DontCull of the model.
    if (mData.mModel->mMdf.field_0x10)
        mFrontPlaneFade = 0;
    if (mData.mModel->mMdf.field_0x14)
        mInterestFade = 0;
    if (mData.mModel->mMdf.field_0x18)
        field_0x10 = 0;
}

#ifdef NON_MATCHING
// Puts each shader of the model that has bit 11 of its properties in the level's floor table.
// 4 of 112 words differ: the next count and the next sub-model trade s3 and s4. Tried: the two steps
// in either order, for, do and while (count--) loops, an if/else for the first sub-model, a
// reference to the shader list, and a second GetCount call.
void EIStaticModel::RegisterFloor()
{
    if (mData.mModel) {
        int count = mData.mModel->mSubModels.GetCount();
        ESubModel *sub = count ? &mData.mModel->mSubModels[0] : 0;
        EOrderTableData data;
        data.SetDefaults();
        data.mOwner = this;
        data.mCallback = AnimOrderTableCallback;
        data.field_0x1c = (int)((u8 *)this + 0x184);
        if (mAnimController && mAnimController->GetNodeCount()) {
            u32 flags = (u32)mAnimController | (mData.mModel->field_0x9c != 0);
            data.field_0x30[0] = flags;
            data.field_0x18 = flags;
        } else {
            data.field_0x18 = (int)&mMatrix;
            data.field_0x30[0] = 0;
        }
        while (count) {
            int shaders = sub->mShaders.GetCount();
            ESubModelShader *shader = shaders ? &sub->mShaders[0] : 0;
            for (int i = 0; i < shaders; i++) {
                if (!shader->mShader)
                    shader->mShader = (ERShader *)_shaderman.AddRef(shader->mShaderId, 0, 0);
                EShaderDef &def = shader->mShader->GetShader()->mDef;
                if (def.mProperties & 0x800) {
                    data.mPlayer = (int)shader->mDL;
                    data.field_0x30[1] = (int)shader->mShader;
                    data.field_0x4 = def.mProperties;
                    mLevel->RegisterFloor(data);
                }
                shader++;
            }
            count--;
            count--;
            sub++;
        }
    }
}
#endif

// Wii: in the unnamed namespace. Half a tile more on each side.
static inline void ExpandBoundingBox(EBound3 &bounds)
{
    EVec3 points[2];
    points[0] = EVec3(bounds.mMin.x - 0.5f, bounds.mMin.y - 0.5f, bounds.mMin.z);
    points[1] = EVec3(bounds.mMax.x + 0.5f, bounds.mMax.y + 0.5f, bounds.mMax.z);
    bounds.Add(points, 2);
}

#ifdef NON_MATCHING
// The logic is complete. 167 of the game's 177 words are the same once the two are aligned (130
// differ in place). The game keeps the wider of width and height in a register of its own (f1, a
// copy of f5) and copies it back to f5 for the test against the depth; ours has one register for
// both. Tried: an inline Max by value with one and two results, nested and in two statements, the
// ?: form both ways round, plain locals with a copy between the two tests, and Max for the first
// test only.
static inline f32 Max(f32 a, f32 b)
{
    f32 max = a;
    if (a <= b)
        max = b;
    return max;
}

void EIStaticModel::SetupBounds()
{
    if (mData.mModel) {
        mData.mModel->CalcOrientedBoundSphere(mMatrix, mData.mBoundSphere);
        EBound3 bounds(0.0f);
        bounds.Transform(mData.mModel->mBound, mMatrix);
        if (mIsShadow) {
            EVec3 center = bounds.Center();
            EVec3 size;
            center.z = 0.0f;
            f32 widest = Max(bounds.mMax.x - bounds.mMin.x, bounds.mMax.y - bounds.mMin.y);
            f32 width = widest;
            f32 depth = bounds.mMax.z - bounds.mMin.z;
            if (width <= depth)
                widest = depth;
            size.x = widest * 5.0f;
            size.y = widest * 5.0f;
            size.z = 1.0f;
            bounds.mMin = center - size;
            bounds.mMax = center + size;
        }
        if (!mIsWall)
            ExpandBoundingBox(bounds);
        if (mLevel)
            mLevel->SetBounds(this, bounds);
        else
            mBounds = bounds;
    }
}
#endif
