#include "engine/resource/REffectsEmitter.h"

// SafeDelete is the key function, so the vtable is emitted here.
void REffectsEmitter::SafeDelete()
{
    delete this;
}

const ETypeInfo *REffectsEmitter::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *REffectsEmitter::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 REffectsEmitter::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 REffectsEmitter::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *REffectsEmitter::New()
{
    return new REffectsEmitter;
}

void REffectsEmitter::Construct(REffectsEmitter *object)
{
    new (object) REffectsEmitter;
}

void REffectsEmitter::Destruct(REffectsEmitter *object)
{
    object->REffectsEmitter::~REffectsEmitter();
}
