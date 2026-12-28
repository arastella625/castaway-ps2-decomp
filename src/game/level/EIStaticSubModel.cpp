#include "base/core/EBoundTreeNode.h"
#include "base/core/EFile.h"
#include "base/core/EStream.h"
#include "common/eastl.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/ERC.h"
#include "game/EHouse.h"
#include "game/level/EIStaticModel.h"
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
    return (InstanceData *)&mBoundSphere;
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
        stream >> mModelID >> *(u32 *)&mSubModelIndex >> mBoundSphere;
    SetupModel();
}

void EIStaticSubModel::Load(EFile &file)
{
    DeallocateModel();
    EInstance::Load(file);
    if (m_typeInfo.mNoName == 0)
        file >> mModelID >> *(u32 *)&mSubModelIndex >> mBoundSphere;
    SetupModel();
}

void EIStaticSubModel::Write(EStream &stream)
{
    stream << mInstanceID << mLevel << mBoundNode << mInstanceFlags << mBounds;
    stream << mModelID << (u32)mSubModelIndex << mBoundSphere;
}

void EIStaticSubModel::GetBoundSphere(EBoundSphere &sphere)
{
    sphere = mBoundSphere;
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
    mModel->mSubModels[mSubModelIndex].DrawWireFrame(erc);
}

bool EIStaticSubModel::HasModifiableColor()
{
    return false;
}

void EIStaticSubModel::ModifyColor(u32 color)
{
    mModifiableColor = color;
}

u32 EIStaticSubModel::GetModifiableColor()
{
    return mModifiableColor;
}

void EIStaticSubModel::RealizeShaderTuning()
{
    RebuildShaders();
}

void EIStaticSubModel::BuildDigests()
{
    ESubModel &sub = mModel->mSubModels[mSubModelIndex];
    mNumDigests = sub.mShaders.GetCount();
    mDigests = (EIStaticModel::Digest *)MainHeap()->MallocWrapper(mNumDigests * sizeof(EIStaticModel::Digest), 0);
    EIStaticModel::Digest *digest = mDigests;
    mModifiableColor = 0;
    for (int i = 0; i < mNumDigests; i++, digest++) {
        ESubModelShader &shader = sub.mShaders[i];
        digest->mDL = shader.mDL;
        digest->mSortKey = sub.field_0xc;
        digest->field_0x2 = 0;
        digest->mShader = (ERShader *)_shaderman.AddRef(shader.mShaderId, 0, 0);
        digest->UpdateShaderFlags();
    }
    if (mModel->mMdf.field_0x10)
        mFrontPlaneFade = 0;
    if (mModel->mMdf.field_0x14)
        mInterestFade = 0;
    if (mModel->mMdf.field_0x18)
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
