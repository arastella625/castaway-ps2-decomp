#include "game/ISimInstance.h"
#include "game/level/EILight.h"
#include "game/level/ERLevel.h"

EStorable *ISimInstance::New()
{
    return new ISimInstance;
}

void ISimInstance::Construct(ISimInstance *object)
{
    new (object) ISimInstance;
}

void ISimInstance::Destruct(ISimInstance *object)
{
    object->ISimInstance::~ISimInstance();
}

void ISimInstance::SafeDelete()
{
    delete this;
}

const ETypeInfo *ISimInstance::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ISimInstance::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ISimInstance::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ISimInstance::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void ISimInstance::Create(cXObject *object, EHouse *house)
{
}

void ISimInstance::OrientSubObject(cXObject *object)
{
}

void ISimInstance::SetObjOrient()
{
}

void ISimInstance::SetCarryOrient()
{
}

void ISimInstance::CreateShadow()
{
}

void ISimInstance::InsertSubModelsInHouse(ERLevel *level)
{
}

void ISimInstance::RemoveSubModelsFromHouse(ERLevel *level)
{
}

void ISimInstance::PropigateFlagsToSubModels()
{
}

ISimInstance *ISimInstance::GetShadow()
{
    return 0;
}

void ISimInstance::CleanupStuff(ERLevel *level)
{
}

void ISimInstance::SetOutOfWorld()
{
}

void ISimInstance::StartBurp()
{
}

int ISimInstance::GetTreeType()
{
    return 4;
}

EVec3 ISimInstance::GetObCenter()
{
    return mData.mBoundSphere.mCenter;
}

bool ISimInstance::IsMultiTilePart()
{
    return false;
}

void ISimInstance::SetCursFlags(u32 flags)
{
    mFlags = flags;
}

u32 ISimInstance::GetCursFlags()
{
    return mFlags;
}

ISimInstance *ISimInstance::GetSimInstance()
{
    return this;
}

void ISimInstance::SetPlacementError(bool error)
{
    SetHighlight(4, error);
}

void ISimInstance::SetHighlight(u32 mask, bool on)
{
    if (on)
        mFlags |= mask;
    else
        mFlags &= ~mask;
}

ISimInstance::ISimInstance()
{
    mObject = 0;
    mFlags = 0;
    _ERRORLight = EVec3(2.0f, 0.0f, 0.0f);
    _ERRORLightCur.mNumDirectional = 0;
    _ERRORLightCur.mNumPoints = 0;
    _ERRORLightCur.mAmbient = _ERRORLight;
    mLights[0] = 0;
    mLights[1] = 0;
    mInteractionsFrame = 0;
    mInstanceFlags |= 0x400000;
}

ISimInstance::~ISimInstance()
{
    if (mObject)
        mObject = 0;
    if (mLights[0])
        mLights[0]->GetLevel()->RemoveLight(mLights[0]);
    delete mLights[0];
    mLights[0] = 0;
    if (mLights[1])
        mLights[1]->GetLevel()->RemoveLight(mLights[1]);
    delete mLights[1];
    mLights[1] = 0;
}

void *ISimInstance::operator new(unsigned int size)
{
    void *block = MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
    memset(block, 0, size);
    return block;
}

void *ISimInstance::operator new(unsigned int size, void *where)
{
    return where;
}

// Where the last node of its skeleton is.
EVec3 ISimInstance::GetLastNodePos()
{
    int count = mAnimController.GetNodeCount();
    if (count) {
        EMat4 mat;
        mAnimController.CalcNodeOrient(count - 1, mat);
        EVec3 &row = *(EVec3 *)mat.m[3];
        EVec3 pos(row);
        return pos;
    }
    return EVec3(0.0f);
}
