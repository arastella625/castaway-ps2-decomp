#include "engine/resource/ERCharacter.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERCharacter::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERCharacter::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERCharacter::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERCharacter::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERCharacter::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}
void ERCharacter::Refresh(EFile *file)
{
    if (file) {
        Load(*file);
    }
}

void *ERCharacter::operator new(unsigned int size)
{
    return _characterman.Alloc(size, 8);
}

void *ERCharacter::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERCharacter::New()
{
    return new ERCharacter;
}

void ERCharacter::Construct(ERCharacter *object)
{
    new (object) ERCharacter;
}

void ERCharacter::Destruct(ERCharacter *object)
{
    object->ERCharacter::~ERCharacter();
}
