#include "engine/resource/REffectsAttachment.h"

// SafeDelete is the key function, so the vtable is emitted here.
void REffectsAttachment::SafeDelete()
{
    delete this;
}

const ETypeInfo *REffectsAttachment::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *REffectsAttachment::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 REffectsAttachment::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 REffectsAttachment::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *REffectsAttachment::New()
{
    return new REffectsAttachment;
}

void REffectsAttachment::Construct(REffectsAttachment *object)
{
    new (object) REffectsAttachment;
}

void REffectsAttachment::Destruct(REffectsAttachment *object)
{
    object->REffectsAttachment::~REffectsAttachment();
}
