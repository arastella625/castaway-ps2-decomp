#include "engine/resource/ERBinary.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERBinary::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERBinary::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERBinary::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERBinary::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERBinary::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *ERBinary::New()
{
    return new ERBinary;
}

void ERBinary::Construct(ERBinary *object)
{
    new (object) ERBinary;
}

void ERBinary::Destruct(ERBinary *object)
{
    object->ERBinary::~ERBinary();
}
