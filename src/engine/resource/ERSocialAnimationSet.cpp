#include "engine/resource/ERSocialAnimationSet.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERSocialAnimationSet::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERSocialAnimationSet::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERSocialAnimationSet::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERSocialAnimationSet::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERSocialAnimationSet::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *ERSocialAnimationSet::New()
{
    return new ERSocialAnimationSet;
}

void ERSocialAnimationSet::Construct(ERSocialAnimationSet *object)
{
    new (object) ERSocialAnimationSet;
}

void ERSocialAnimationSet::Destruct(ERSocialAnimationSet *object)
{
    object->ERSocialAnimationSet::~ERSocialAnimationSet();
}
