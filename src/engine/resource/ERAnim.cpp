#include "engine/resource/ERAnim.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERAnim::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERAnim::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERAnim::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERAnim::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERAnim::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *ERAnim::operator new(unsigned int size)
{
    return _animman.Alloc(size, 8);
}

void *ERAnim::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERAnim::New()
{
    return new ERAnim;
}

void ERAnim::Construct(ERAnim *object)
{
    new (object) ERAnim;
}

void ERAnim::Destruct(ERAnim *object)
{
    object->ERAnim::~ERAnim();
}

void ERAnim::Refresh(EFile *file)
{
    if (file) {
        Load(file);
    }
}
