#include "engine/graphics/EAnimNodeData.h"
#include "common/eastl.h"

// SafeDelete is the key function, so the vtable is emitted here.
void EAnimNodeDataPos::SafeDelete()
{
    delete this;
}

const ETypeInfo *EAnimNodeDataPos::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EAnimNodeDataPos::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EAnimNodeDataPos::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EAnimNodeDataPos::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *EAnimNodeDataPos::New()
{
    return new EAnimNodeDataPos;
}

void EAnimNodeDataPos::Construct(EAnimNodeDataPos *object)
{
    new (object) EAnimNodeDataPos;
}

void EAnimNodeDataPos::Destruct(EAnimNodeDataPos *object)
{
    object->EAnimNodeDataPos::~EAnimNodeDataPos();
}

// SafeDelete is the key function, so the vtable is emitted here.
void EMorphWeightChannelNodeDataPos::SafeDelete()
{
    delete this;
}

const ETypeInfo *EMorphWeightChannelNodeDataPos::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EMorphWeightChannelNodeDataPos::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EMorphWeightChannelNodeDataPos::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EMorphWeightChannelNodeDataPos::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *EMorphWeightChannelNodeDataPos::New()
{
    return new EMorphWeightChannelNodeDataPos;
}

void EMorphWeightChannelNodeDataPos::Construct(EMorphWeightChannelNodeDataPos *object)
{
    new (object) EMorphWeightChannelNodeDataPos;
}

void EMorphWeightChannelNodeDataPos::Destruct(EMorphWeightChannelNodeDataPos *object)
{
    object->EMorphWeightChannelNodeDataPos::~EMorphWeightChannelNodeDataPos();
}
