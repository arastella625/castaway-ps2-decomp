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

void *EIStaticSubModel::GetInstanceData()
{
    return &mBoundSphere;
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
