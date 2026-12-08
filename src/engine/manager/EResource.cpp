#include "game/level/EResource.h"

// Wii: engine/manager holds these. SafeDelete is the first virtual defined out of line, so
// EResource's vtable is emitted with this file.

void EResource::SafeDelete()
{
    delete this;
}

const ETypeInfo *EResource::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EResource::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EResource::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EResource::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}
