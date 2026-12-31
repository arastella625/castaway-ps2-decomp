#include "game/level/EIStaticModel.h"
#include "base/core/EBoundTreeNode.h"
#include "base/core/EStream.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec3Length.h"
#include "common/EVec4.h"
#include "common/eastl.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/manager/EModelManager.h"
#include "engine/manager/EShaderManager.h"
#include "game/EHouse.h"
#include "game/interactor/CameraManager.h"
#include "game/level/ELevelDrawDataAnim.h"
#include "game/level/EOrderTableData.h"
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

// Wii: Normalize3__5EVec4Fv. Setup writes 0 over the 1, but the constant is still loaded for it.
static inline void Normalize3(EVec4 &v)
{
    Normalize(v);
    v.w = 1.0f;
}

// The orientation is the matrix without its scale.
void EIStaticModel::Setup(EInstance *parent, EAnimController *anim)
{
    mOrient = mMatrix;
    Normalize3(mOrient[0]);
    mOrient[0].w = 0.0f;
    Normalize3(mOrient[1]);
    mOrient[1].w = 0.0f;
    Normalize3(mOrient[2]);
    mOrient[2].w = 0.0f;
    SetupModel(parent, anim);
    SetupBounds();
}

// The matrix has the old model's scale in it; the new one's takes its place.
void EIStaticModel::SetupModel(EInstance *parent, EAnimController *anim)
{
    if (mData.mModel && mData.mModel->GetResId() == mData.mModelID)
        return;
    f32 oldScale = mData.mModel ? mData.mModel->mScale : 1.0f;
    mIsShadow = (int)parent;
    mAnimController = anim;
    DeallocateModelInline();
    if (mData.mModelID) {
        mData.mModel = (ERModel *)_modelman.AddRef(mData.mModelID, 0, 0);
        if (!mData.mModel)
            return;
        if (mData.mModel->GetNumLattices())
            mData.mModel->Detach();
        BuildDigests();
    }
    f32 scale = mData.mModel ? mData.mModel->mScale : 1.0f;
    if (scale != oldScale)
        mMatrix.PreScale(scale / oldScale);
    if (mData.mModel->HasModifiableColor())
        mData.mModifiableColor = 0;
}

// Each shader is drawn at once, or put in the order table when it blends or the model is faded.
void EIStaticModel::Draw(ELevelDrawData &data)
{
    if (!mData.mModel)
        return;
    if (mData.field_0x30 && mLevel->mWallFadeState == 2)
        return;
    bool faded = mFade < 1.0f;
    ELights *lights = 0;
    EMat4 *matrix = GetDrawMatrix();
    data.ModelMatrix(matrix);
    if (!mIsShadow) {
        lights = &mData.mLights;
        CalcLights(mData.mBoundSphere.mCenter, *lights, false, false);
        data.Lights(lights);
    }
    EOrderTableData entry;
    entry.SetDefaults();
    entry.field_0x18 = (int)matrix;
    entry.field_0x1c = (int)lights;
    entry.mCallback = AnimOrderTableCallback;
    entry.mPos = &mData.mBoundSphere.mCenter;
    entry.mOwner = this;
    bool sent = false;
    Digest *digest = mData.mDigests;
    for (int count = mData.mNumDigests; count; count--, digest++) {
        if (!faded && !(digest->mFlags & 0x10000)) {
            if (!sent) {
                sent = true;
                data.Lights((ELights *)entry.field_0x1c);
                if (mAnimController)
                    data.AnimController(mAnimController, mMatsInDLs);
                else
                    data.ModelMatrix(matrix);
            }
            data.ChangeShader(digest->mShader, 0);
            data.mRC->DisplayList(digest->mDL);
        } else {
            entry.mPlayer = (int)digest->mDL;
            entry.field_0x30[0] = (u32)mAnimController | mMatsInDLs;
            entry.field_0x30[1] = (int)digest->mShader;
            entry.field_0x8[0] = digest->mShader->GetShader()->mDef.mSortOffset;
            entry.field_0x4 = digest->mFlags & 0x7e00;
            mLevel->InsertInOrderTable(entry);
        }
    }
}

// The whole model in the shadow's shader; the caller has sent the matrix that flattens it.
void EIStaticModel::DrawAsShadow(ELevelDrawData &data)
{
    if (!mData.mModel || IsHidden())
        return;
    if (mAnimController && mAnimController->GetNodeMatrices() && mAnimController->IsEnabled())
        data.AnimController(mAnimController, mMatsInDLs);
    else
        data.ModelMatrix(GetDrawMatrix());
    Digest *digest = mData.mDigests;
    for (int count = mData.mNumDigests; count; count--, digest++) {
        if ((digest->mFlags & 0x801) || (digest->field_0x2 & 8))
            continue;
        data.ChangeShaderShadow(digest->mShader);
        data.mRC->DisplayList(digest->mDL);
    }
}

// Wii: EMat4's operator*=. It returns the matrix by value, so the caller has a spare copy.
static inline EMat4 MultiplyBy(EMat4 &mat, const EMat4 &by)
{
    EMat4 product;
    product.Mult4x4(mat, by);
    CopyMat4(&mat, product);
    return mat;
}

#ifdef NON_MATCHING
// In a room the shadow lies on the floor, flattened along the light's direction before the camera's
// matrix; outside the model is drawn with the camera's alone.
// The logic is complete. 100 of 146 words are the same once the two are aligned, and all the rest
// follow from one thing: ours keeps the shadow matrix's address in s0 across the calls, where the
// game works it out again for each, so this and data are in s2 and s1 for the game's s1 and s0. Tried:
// the multiplication as a function, a member, a macro and written out, do { } while (0) around each
// step, the matrix as an array or at the function's top, and the whole branch as an inline function.
void EIStaticModel::DrawShadow(ELevelDrawData &data)
{
    if (!mData.mModel)
        return;
    if (mAnimController && mAnimController->GetNodeMatrices() && mAnimController->IsEnabled())
        data.AnimController(mAnimController, mMatsInDLs);
    else
        data.ModelMatrix(GetDrawMatrix());
    s16 id, room;
    GetLocationId(id, room);
    if (room < 0)
        return;
    if (room) {
        EVec3 dir;
        CalcShadowLight(dir, room);
        EMat4 shadow;
        shadow.Scale(EVec3(1.0f, 1.0f, 0.0f));
        shadow.m[2][0] = -dir.x / dir.z;
        shadow.m[2][1] = -dir.y / dir.z;
        MultiplyBy(shadow, ((E3DWindow *)EWindow::m_pCurrent3DWindow)->mLookAt);
        data.mRC->ViewMatrix(&shadow, 0, 0.0f);
        data.DirtyViewMatrix();
    } else {
        data.ViewMatrix(&data.mViewMatrix);
    }
    DrawAsShadow(data);
}
#endif
