#include "engine/graphics/ERFont.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERFont::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERFont::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERFont::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERFont::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERFont::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *ERFont::operator new(unsigned int size)
{
    return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

void *ERFont::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERFont::New()
{
    return new ERFont;
}

void ERFont::Construct(ERFont *object)
{
    new (object) ERFont;
}

void ERFont::Destruct(ERFont *object)
{
    object->ERFont::~ERFont();
}
