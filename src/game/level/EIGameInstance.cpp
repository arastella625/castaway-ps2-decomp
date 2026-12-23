#include "engine/graphics/EInstance.h"
#include "common/eastl.h"

EStorable *EIGameInstance::New()
{
    return new EIGameInstance;
}

void EIGameInstance::Construct(EIGameInstance *object)
{
    new (object) EIGameInstance;
}

void EIGameInstance::Destruct(EIGameInstance *object)
{
    object->EIGameInstance::~EIGameInstance();
}

void EIGameInstance::SafeDelete()
{
    delete this;
}

const ETypeInfo *EIGameInstance::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EIGameInstance::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EIGameInstance::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EIGameInstance::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EIGameInstance::EIGameInstance()
{
}

EIGameInstance::~EIGameInstance()
{
}
