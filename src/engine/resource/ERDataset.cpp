#include "engine/resource/ERDataset.h"

void ERDataset::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERDataset::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERDataset::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERDataset::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERDataset::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void ERDataset::Load(EFile &a)
{
}
