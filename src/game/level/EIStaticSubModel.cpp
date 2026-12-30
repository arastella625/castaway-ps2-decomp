#include "base/core/EBoundTreeNode.h"
#include "base/core/EFile.h"
#include "base/core/EStream.h"
#include "common/eastl.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/EPS2RC.h"
#include "engine/graphics/ERC.h"
#include "game/EHouse.h"
#include "game/level/EIStaticModel.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/EOrderTableData.h"
#include "game/level/ERLevelStream.h"

// The game has this out of line too (EInstance.cpp), but EIStaticSubModel's destructor contains it.
inline EInstance::~EInstance()
{
    RemoveFromLevel();
}

// Wii: a function; inlined on PS2 (Load).
static inline EFile &operator>>(EFile &file, EBoundSphere &sphere)
{
    file.Read(&sphere.mCenter, sizeof(EVec3));
    file.Read(&sphere.mRadius, sizeof(f32));
    return file;
}

EIStaticSubModel::EIStaticSubModel()
{
    mData.mModelID = 0;
    mSubModelIndex = 0;
    mData.mModel = 0;
    mData.mDigests = 0;
    mData.mNumDigests = 0;
    mData.mBoundSphere = 0.0f;
    mData.mModifiableColor = 0;
    mData.field_0x30 = 0;
}

EStorable *EIStaticSubModel::New()
{
    return new EIStaticSubModel;
}

void EIStaticSubModel::Construct(EIStaticSubModel *object)
{
    new (object) EIStaticSubModel;
}

void EIStaticSubModel::Destruct(EIStaticSubModel *object)
{
    object->EIStaticSubModel::~EIStaticSubModel();
}

void EIStaticSubModel::SafeDelete()
{
    delete this;
}

const ETypeInfo *EIStaticSubModel::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EIStaticSubModel::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EIStaticSubModel::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EIStaticSubModel::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *EIStaticSubModel::operator new(unsigned int size)
{
    return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
}

void *EIStaticSubModel::operator new(unsigned int size, void *where)
{
    return where;
}

InstanceData *EIStaticSubModel::GetInstanceData()
{
    return &mData;
}

int EIStaticSubModel::GetSubModelId()
{
    return mSubModelIndex;
}

EIStaticSubModel *EIStaticSubModel::GetStaticSubModel()
{
    return this;
}

EIStaticSubModel::~EIStaticSubModel()
{
    Deallocate();
    mLevel = 0;
}

void EIStaticSubModel::Deallocate()
{
    DeallocateModel();
}

void EIStaticSubModel::Read(EStream &stream)
{
    DeallocateModel();
    EInstance::Read(stream);
    if (m_typeInfo.mNoName == 0)
        stream >> mData.mModelID >> *(u32 *)&mSubModelIndex >> mData.mBoundSphere;
    SetupModel();
}

void EIStaticSubModel::Load(EFile &file)
{
    DeallocateModel();
    EInstance::Load(file);
    if (m_typeInfo.mNoName == 0)
        file >> mData.mModelID >> *(u32 *)&mSubModelIndex >> mData.mBoundSphere;
    SetupModel();
}

void EIStaticSubModel::Write(EStream &stream)
{
    stream << mInstanceID << mLevel << mBoundNode << mInstanceFlags << mBounds;
    stream << mData.mModelID << (u32)mSubModelIndex << mData.mBoundSphere;
}

void EIStaticSubModel::GetBoundSphere(EBoundSphere &sphere)
{
    sphere = mData.mBoundSphere;
}

void EIStaticSubModel::DeallocateModel()
{
    DeallocateModelInline();
}

int EIStaticSubModel::VisibilityTest(E3DWindow &window)
{
    return window.Test(mBounds);
}

void EIStaticSubModel::DrawWireFrame(ERC *erc)
{
    erc->ModelMatrixId();
    mData.mModel->mSubModels[mSubModelIndex].DrawWireFrame(erc);
}

bool EIStaticSubModel::HasModifiableColor()
{
    return false;
}

void EIStaticSubModel::ModifyColor(u32 color)
{
    mData.mModifiableColor = color;
}

u32 EIStaticSubModel::GetModifiableColor()
{
    return mData.mModifiableColor;
}

void EIStaticSubModel::RealizeShaderTuning()
{
    RebuildShaders();
}

void EIStaticSubModel::BuildDigests()
{
    ESubModel &sub = mData.mModel->mSubModels[mSubModelIndex];
    mData.mNumDigests = sub.mShaders.GetCount();
    mData.mDigests = (EIStaticModel::Digest *)MainHeap()->MallocWrapper(mData.mNumDigests * sizeof(EIStaticModel::Digest), 0);
    EIStaticModel::Digest *digest = mData.mDigests;
    mData.mModifiableColor = 0;
    for (int i = 0; i < mData.mNumDigests; i++, digest++) {
        ESubModelShader &shader = sub.mShaders[i];
        digest->mDL = shader.mDL;
        digest->mSortKey = sub.field_0xc;
        digest->field_0x2 = 0;
        digest->mShader = (ERShader *)_shaderman.AddRef(shader.mShaderId, 0, 0);
        digest->UpdateShaderFlags();
    }
    if (mData.mModel->mMdf.field_0x10)
        mFrontPlaneFade = 0;
    if (mData.mModel->mMdf.field_0x14)
        mInterestFade = 0;
    if (mData.mModel->mMdf.field_0x18)
        field_0x10 = 0;
}

bool EIStaticSubModel::IsLevel()
{
    InstanceData *data = GetInstanceData();
    if (!data || !data->mModel)
        return false;
    return data->mModel->mSubModels[GetSubModelId()].mQuadTrees.GetSize() > 0;
}

void EIStaticSubModel::GetSubModelShaderIndexList(TArray<u32, TArrayDefaultAllocator> &list, E3DWindow *window)
{
    int index = GetSubModelId();
    ESubModel &sub = GetInstanceData()->mModel->mSubModels[index];
    list.RemoveAll();
    for (ERedBlackTreeNode *node = sub.mQuadTrees.Head(); node; node = ERedBlackTree::Next(node))
        ((EQuadTree *)ERedBlackTree::GetValue(node))->GetSMSListForFrustumVisibility(window, list);
}

void EIStaticSubModel::GetSubModelShaderIndexList(TArray<u32, TArrayDefaultAllocator> &list,
                                                  TArray<u32, TArrayDefaultAllocator> &other, E3DWindow *window,
                                                  TArray<EVec3, TArrayDefaultAllocator> &points)
{
    int index = GetSubModelId();
    ESubModel &sub = GetInstanceData()->mModel->mSubModels[index];
    list.RemoveAll();
    for (ERedBlackTreeNode *node = sub.mQuadTrees.Head(); node; node = ERedBlackTree::Next(node))
        ((EQuadTree *)ERedBlackTree::GetValue(node))->GetSMSListForFrustumVisibility(window, list, other, points);
}

extern EVec3 s_vDistantPointToForceSkySortOrder; // 0x50AC90  Wii's name

void EIStaticSubModel::OrderTableCallback(ELevelDrawData &data, EOrderTableData *entry)
{
    EIStaticSubModel *owner = (EIStaticSubModel *)entry->mOwner;
    ERC *erc = data.mRC;
    EDL *dl = (EDL *)entry->mPlayer;
    ERShader *shader = (ERShader *)entry->field_0x30[1];
    u32 color = owner->GetModifiableColor();
    data.ChangeShader(shader, color);
    erc->DisplayList(dl);
}

void EIStaticSubModel::SkyOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry)
{
    EIStaticSubModel *owner = (EIStaticSubModel *)entry->mOwner;
    EDL *dl = (EDL *)entry->mPlayer;
    ERShader *shader = (ERShader *)entry->field_0x30[1];
    u32 color = owner->GetModifiableColor();
    data.ChangeShader(shader, color);
    data.mRC->DisplayList(dl);
}

// The camera's rotation undone about the piece's own centre, so its front stays to the viewer.
void EIStaticSubModel::FaceOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry)
{
    EIStaticSubModel *owner = (EIStaticSubModel *)entry->mOwner;
    ERC *erc = data.mRC;
    ERShader *shader = (ERShader *)entry->field_0x30[1];
    EMat4 matrix(*owner->mData.mModel->GetScaleMatrix());
    EVec3 center(*entry->mPos);
    matrix.PostTranslate(EVec3(-center.x, -center.y, -center.z));
    EMat4 face;
    face.Transpose(*(const EMat4 *)((u8 *)data.mWindow + 0xa0));
    face.m[0][3] = face.m[1][3] = face.m[2][3] = 0.0f;
    EMat4 product;
    product.Mult4x4(matrix, face);
    matrix = product;
    matrix.PostTranslate(center);
    data.ForceModelMatrix(&matrix);
    data.DirtyModelMatrix();
    EDL *dl = (EDL *)entry->mPlayer;
    data.ChangeShader(shader, owner->GetModifiableColor());
    erc->DisplayList(dl);
}

void EIStaticSubModel::DrawBeforeLevel(ELevelDrawData &data, EOrderTableData &entry,
                                       const DigestGeomShaderPtr *digest, bool sort)
{
    if (!sort && !(entry.field_0x4 & 0x10000)) {
        data.ModelMatrix((const EMat4 *)entry.field_0x18);
        data.ChangeShader(digest->mShader, 0);
        data.mRC->DisplayList(digest->mDL);
    } else {
        entry.mPlayer = (int)digest->mDL;
        entry.field_0x30[0] = 0;
        entry.field_0x30[1] = (int)digest->mShader;
        entry.field_0x4 = digest->mFlags;
        entry.field_0x8[0] = digest->mShader->GetShader()->mDef.mSortOffset;
        mLevel->InsertInOrderTable(entry);
    }
}

#ifdef NON_MATCHING
// The logic is complete. 89 of the game's 92 words are the same once aligned (44 match in place).
// Only the IsSortEnabled test differs: the game compares 0 < x and flips the result (sltu, xori)
// where ours tests x == 0 (sltiu). Tried about 25 spellings, all sltiu: !x, x == 0, x <= 0, an
// unsigned, pointer and enum field, bool locals, a nested inline, the && form.
void EIStaticSubModel::DrawNormal(ELevelDrawData &data, EOrderTableData &entry,
                                  const DigestGeomShaderPtr *digest, bool sort)
{
    entry.mPlayer = (int)digest->mDL;
    entry.field_0x30[0] = 0;
    ERShader *shader = digest->mShader;
    if (shader->GetCurrentShader())
        shader = shader->GetCurrentShader();
    entry.field_0x30[1] = (int)shader;
    entry.field_0x4 = digest->mFlags;
    if (digest->mFlags & 0xc)
        entry.mCallback = FaceOrderTableCallback;
    else
        entry.mCallback = OrderTableCallback;
    bool sorted = false;
    if (sort || (digest->mFlags & 0x10000)) {
        sorted = true;
        if (!data.IsSortEnabled())
            sorted = false;
    }
    if (!sorted) {
        data.ModelMatrix((const EMat4 *)entry.field_0x18);
        entry.mCallback(data, &entry);
    } else {
        entry.field_0x8[0] = digest->mShader->GetShader()->mDef.mSortOffset;
        mLevel->InsertInOrderTable(entry);
    }
}
#endif

void EIStaticSubModel::Draw(ELevelDrawData &data)
{
    bool sort = false;
    if (mFade < 1.0f || mData.field_0x30)
        sort = true;
    EOrderTableData entry;
    entry.SetDefaults();
    entry.mOwner = this;
    entry.field_0x1c = (int)mLevel->GetOuterLotLights();
    entry.mPos = &mData.mBoundSphere.mCenter;
    entry.field_0x18 = (int)mData.mModel->GetScaleMatrix();
    entry.mCallback = OrderTableCallback;
    data.Lights((ELights *)entry.field_0x1c);
    DigestGeomShaderPtr *digest = mData.mDigests;
    int count = mData.mNumDigests;
    bool level = IsLevel();
    if (level)
        GetSubModelShaderIndexList(mShaderIndices, data.mWindow);
    u32 size = mShaderIndices.GetCount();
    if (digest->mFlags & 0x200) {
        entry.field_0x1c = (int)mLevel->GetSkyLights();
        data.Lights((ELights *)entry.field_0x1c);
        entry.mCallback = SkyOrderTableCallback;
        entry.field_0x18 = (int)&data;
        entry.mPos = &s_vDistantPointToForceSkySortOrder;
        if (level) {
            for (u32 i = 0; i < size; i++)
                DrawBeforeLevel(data, entry, &mData.mDigests[mShaderIndices[i]], sort);
        } else {
            while (count) {
                DrawBeforeLevel(data, entry, digest, sort);
                count--;
                digest++;
            }
        }
    } else if (digest->mFlags & 0x800) {
        data.ModelMatrix((const EMat4 *)entry.field_0x18);
        if (level) {
            for (u32 i = 0; i < size; i++) {
                DigestGeomShaderPtr *seen = &mData.mDigests[mShaderIndices[i]];
                data.ChangeShader(seen->mShader, GetModifiableColor());
                data.mRC->DisplayList(seen->mDL);
            }
        } else {
            while (count) {
                data.ChangeShader(digest->mShader, GetModifiableColor());
                data.mRC->DisplayList(digest->mDL);
                count--;
                digest++;
            }
        }
    } else {
        if (level) {
            for (u32 i = 0; i < size; i++)
                DrawNormal(data, entry, &mData.mDigests[mShaderIndices[i]], sort);
        } else {
            while (count) {
                DrawNormal(data, entry, digest, sort);
                count--;
                digest++;
            }
        }
    }
}

void EIStaticSubModel::DrawWithShadow(ELevelDrawData &data, EMat4 &mat, E3DWindow *window, f32 alpha)
{
    if (mData.mModel) {
        data.Lights(mLevel->GetOuterLotLights());
        data.ModelMatrix(mData.mModel->GetScaleMatrix());
        EShader::SetShadowAlpha(alpha);
        ((EPS2RC *)data.mRC)->SetShadowModes();
        data.mRC->Texture(_pGfx->GetShadowMapTexture(), 0);
        data.mRC->TextureMatrix(&mat, (ETCTransformSource)0, 0, 0, 0);
        if (IsLevel()) {
            TArray<u32, TArrayDefaultAllocator> list;
            TArray<EVec3, TArrayDefaultAllocator> points;
            GetSubModelShaderIndexList(list, mShaderIndices, window, points);
            u32 size = list.GetCount();
            for (u32 i = 0; i < size; i++) {
                DigestGeomShaderPtr *digest = &mData.mDigests[list[i]];
                data.mRC->DisplayList(digest->mDL);
            }
        } else {
            DigestGeomShaderPtr *digest = mData.mDigests;
            int count = mData.mNumDigests;
            while (count) {
                data.mRC->DisplayList(digest->mDL);
                count--;
                digest++;
            }
        }
    }
}
