#include "game/ISimInstance.h"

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
