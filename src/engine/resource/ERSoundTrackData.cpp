#include "engine/resource/ERSoundTrackData.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERSoundTrackData::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERSoundTrackData::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERSoundTrackData::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERSoundTrackData::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERSoundTrackData::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *ERSoundTrackData::New()
{
    return new ERSoundTrackData;
}

void ERSoundTrackData::Construct(ERSoundTrackData *object)
{
    new (object) ERSoundTrackData;
}

void ERSoundTrackData::Destruct(ERSoundTrackData *object)
{
    object->ERSoundTrackData::~ERSoundTrackData();
}
