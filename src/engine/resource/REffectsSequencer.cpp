#include "engine/resource/REffectsSequencer.h"

// SafeDelete is the key function, so the vtable is emitted here.
void REffectsSequencer::SafeDelete()
{
    delete this;
}

const ETypeInfo *REffectsSequencer::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *REffectsSequencer::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 REffectsSequencer::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 REffectsSequencer::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}
void REffectsSequencer::DelRefSubResources()
{
}

void REffectsSequencer::AddRefSubResources()
{
}

int REffectsSequencer::TryIncrementSubResources()
{
    return 1;
}

EStorable *REffectsSequencer::New()
{
    return new REffectsSequencer;
}

void REffectsSequencer::Construct(REffectsSequencer *object)
{
    new (object) REffectsSequencer;
}

void REffectsSequencer::Destruct(REffectsSequencer *object)
{
    object->REffectsSequencer::~REffectsSequencer();
}
