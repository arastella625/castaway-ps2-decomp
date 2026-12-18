#include "engine/resource/ERSocialAnimationSet.h"
#include "base/core/EDataHeader.h"
#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "base/core/EFile.h"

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

ERSocialAnimationSet::ERSocialAnimationSet() : mAnimations(eastl::allocator())
{
}

ERSocialAnimationSet::~ERSocialAnimationSet()
{
}

// 'SASS' version 2: a count, then a byte and four bytes for each entry.
void ERSocialAnimationSet::Load(EFile *file)
{
    if (!file)
        return;
    EDataHeader header;
    if (!header.Read(*file, 0x53415353, 2, 2))
        return;
    header.GetName();
    field_0x10_a = header.field_0x10;
    int count = 0;
    file->Read(&count, 4);
    for (int i = 0; i < count; i++) {
        AnimSetIndex index;
        file->Read(&index.field_0x0, 1);
        file->Read(&index.field_0x4, 4);
        mAnimations.push_back(index);
    }
}
