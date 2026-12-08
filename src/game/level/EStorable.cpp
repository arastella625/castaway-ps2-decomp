#include "game/level/EStorable.h"

// SafeDelete is the key function, so the vtable and the inline destructor come out here.
void EStorable::SafeDelete()
{
    delete this;
}

const ETypeInfo *EStorable::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EStorable::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EStorable::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EStorable::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void EStorable::Read(EStream &a)
{
}

void EStorable::Write(EStream &a)
{
}

void EStorable::Load(EFile &a)
{
}
