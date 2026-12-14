#include "engine/resource/ERFlash.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERFlash::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERFlash::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERFlash::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERFlash::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERFlash::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *ERFlash::operator new(unsigned int size)
{
    return _flashman.Alloc(size, 8);
}

void *ERFlash::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERFlash::New()
{
    return new ERFlash;
}

void ERFlash::Construct(ERFlash *object)
{
    new (object) ERFlash;
}

void ERFlash::Destruct(ERFlash *object)
{
    object->ERFlash::~ERFlash();
}
