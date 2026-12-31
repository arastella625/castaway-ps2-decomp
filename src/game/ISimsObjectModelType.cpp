// The out-of-line copies of what the object models have inline, and the type-info callbacks.
#define ISIMSOBJECTMODEL_DEFINES_INLINES
#include "game/ISimsObjectModel.h"
#include "game/animation/EParticleObj.h"
#include "engine/manager/EAnimManager.h"
#include "game/EHouse.h"
#include "game/level/EILight.h"
#include "game/level/ERLevel.h"
#include "game/level/EResourceManager.h"

template <>
void TArray<EILight *, TArrayDefaultAllocator>::DeleteAll()
{
    DeleteAllBody();
}

EStorable *ISimsObjectModel::New()
{
    return new ISimsObjectModel;
}

void ISimsObjectModel::Construct(ISimsObjectModel *object)
{
    new (object) ISimsObjectModel;
}

void ISimsObjectModel::Destruct(ISimsObjectModel *object)
{
    object->ISimsObjectModel::~ISimsObjectModel();
}

void *ISimsObjectModel::operator new(unsigned int size)
{
    void *block = MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
    memset(block, 0, size);
    return block;
}

void *ISimsObjectModel::operator new(unsigned int size, void *where)
{
    return where;
}

ISimsObjectModel::~ISimsObjectModel()
{
    if (mHouse)
        ISimsObjectModel::CleanupStuff(mHouse->GetRLevel());
    mSubModels.SafeDeleteAll();
    if (mShader) {
        mShader->DelRef();
        mShader = 0;
    }
    mParticles.DeleteAll();
    if (mPreloadAnim) {
        _animman.DelRefAsync(mPreloadAnim, 1);
        mPreloadAnim = 0;
    }
    if (field_0x5d8) {
        _modelman.DelRefAsync(field_0x5d8, 1);
        field_0x5d8 = 0;
    }
    if (mCursorModel)
        _modelman.DelRef(0xc1a394fd, 1);
}

void ISimsObjectModel::CleanupStuff(ERLevel *level)
{
    if (mLights[0])
        level->RemoveLight(mLights[0]);
    if (mLights[1])
        level->RemoveLight(mLights[1]);
    int count = mPointLights.GetCount();
    for (int i = 0; i < count; i++)
        level->RemoveLight(mPointLights[i]);
    mPointLights.DeleteAll();
    if (mShadow && mShadow != this) {
        level->RemoveInstance(GetShadow());
        delete mShadow;
        mShadow = 0;
    }
    delete mLights[0];
    mLights[0] = 0;
    delete mLights[1];
    mLights[1] = 0;
    mParticles.DeleteAll();
    if (mBulb)
        level->RemoveLight(mBulb);
    delete mBulb;
    mBulb = 0;
    if (mPreloadAnim) {
        _animman.DelRefAsync(mPreloadAnim, 1);
        mPreloadAnim = 0;
    }
}

ISimsWallObjectModel::ISimsWallObjectModel()
{
}

ISimsWallObjectModel::~ISimsWallObjectModel()
{
}

ISimsMultiTileObjectModel::ISimsMultiTileObjectModel()
{
}

ISimsMultiTileObjectModel::~ISimsMultiTileObjectModel()
{
}

ISimsCounterTopObject::ISimsCounterTopObject()
{
}

ISimsCounterTopObject::~ISimsCounterTopObject()
{
}

IShrubObject::IShrubObject()
{
}

IShrubObject::~IShrubObject()
{
}

void ISimsCounterTopObject::Create(cXObject *object, EHouse *house)
{
    mObject = object;
    mHouse = house;
    ISimsCounterTopObject::SetObjOrient();
    SetInitalObjectState();
}

void ISimsWallObjectModel::CreateShadow()
{
}

EStorable *ISimsWallObjectModel::New()
{
    return new ISimsWallObjectModel;
}

void ISimsWallObjectModel::Construct(ISimsWallObjectModel *object)
{
    new (object) ISimsWallObjectModel;
}

void ISimsWallObjectModel::Destruct(ISimsWallObjectModel *object)
{
    object->ISimsWallObjectModel::~ISimsWallObjectModel();
}

void ISimsWallObjectModel::SafeDelete()
{
    delete this;
}

const ETypeInfo *ISimsWallObjectModel::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ISimsWallObjectModel::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ISimsWallObjectModel::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ISimsWallObjectModel::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *ISimsWallObjectModel::operator new(unsigned int size)
{
    void *block = MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
    memset(block, 0, size);
    return block;
}

void *ISimsWallObjectModel::operator new(unsigned int size, void *where)
{
    return where;
}

EStorable *ISimsMultiTileObjectModel::New()
{
    return new ISimsMultiTileObjectModel;
}

void ISimsMultiTileObjectModel::Construct(ISimsMultiTileObjectModel *object)
{
    new (object) ISimsMultiTileObjectModel;
}

void ISimsMultiTileObjectModel::Destruct(ISimsMultiTileObjectModel *object)
{
    object->ISimsMultiTileObjectModel::~ISimsMultiTileObjectModel();
}

void ISimsMultiTileObjectModel::SafeDelete()
{
    delete this;
}

const ETypeInfo *ISimsMultiTileObjectModel::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ISimsMultiTileObjectModel::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ISimsMultiTileObjectModel::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ISimsMultiTileObjectModel::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *ISimsMultiTileObjectModel::operator new(unsigned int size)
{
    void *block = MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
    memset(block, 0, size);
    return block;
}

void *ISimsMultiTileObjectModel::operator new(unsigned int size, void *where)
{
    return where;
}

EStorable *ISimsCounterTopObject::New()
{
    return new ISimsCounterTopObject;
}

void ISimsCounterTopObject::Construct(ISimsCounterTopObject *object)
{
    new (object) ISimsCounterTopObject;
}

void ISimsCounterTopObject::Destruct(ISimsCounterTopObject *object)
{
    object->ISimsCounterTopObject::~ISimsCounterTopObject();
}

void ISimsCounterTopObject::SafeDelete()
{
    delete this;
}

const ETypeInfo *ISimsCounterTopObject::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ISimsCounterTopObject::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ISimsCounterTopObject::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ISimsCounterTopObject::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *ISimsCounterTopObject::operator new(unsigned int size)
{
    void *block = MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
    memset(block, 0, size);
    return block;
}

void *ISimsCounterTopObject::operator new(unsigned int size, void *where)
{
    return where;
}

EStorable *IShrubObject::New()
{
    return new IShrubObject;
}

void IShrubObject::Construct(IShrubObject *object)
{
    new (object) IShrubObject;
}

void IShrubObject::Destruct(IShrubObject *object)
{
    object->IShrubObject::~IShrubObject();
}

void IShrubObject::SafeDelete()
{
    delete this;
}

const ETypeInfo *IShrubObject::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *IShrubObject::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 IShrubObject::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 IShrubObject::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *IShrubObject::operator new(unsigned int size)
{
    void *block = MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
    memset(block, 0, size);
    return block;
}

void *IShrubObject::operator new(unsigned int size, void *where)
{
    return where;
}
