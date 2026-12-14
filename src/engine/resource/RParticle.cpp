#include "engine/resource/RParticle.h"

// SafeDelete is the key function, so the vtable is emitted here.
void RParticle::SafeDelete()
{
    delete this;
}

const ETypeInfo *RParticle::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *RParticle::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 RParticle::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 RParticle::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *RParticle::operator new(unsigned int size)
{
    return _particleman.Alloc(size, 8);
}

void *RParticle::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *RParticle::New()
{
    return new RParticle;
}

void RParticle::Construct(RParticle *object)
{
    new (object) RParticle;
}

void RParticle::Destruct(RParticle *object)
{
    object->RParticle::~RParticle();
}
