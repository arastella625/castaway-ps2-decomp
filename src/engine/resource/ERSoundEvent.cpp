#include "engine/resource/ERSoundEvent.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERSoundEvent::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERSoundEvent::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERSoundEvent::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERSoundEvent::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERSoundEvent::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}
// Wii: the same test, then a tail call of the non-virtual Load.
void ERSoundEvent::Refresh(EFile *file)
{
    if (file) {
        Load(file);
    }
}

void *ERSoundEvent::operator new(unsigned int size)
{
    return g_soundeventman.Alloc(size, 8);
}

void *ERSoundEvent::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERSoundEvent::New()
{
    return new ERSoundEvent;
}

void ERSoundEvent::Construct(ERSoundEvent *object)
{
    new (object) ERSoundEvent;
}

void ERSoundEvent::Destruct(ERSoundEvent *object)
{
    object->ERSoundEvent::~ERSoundEvent();
}
