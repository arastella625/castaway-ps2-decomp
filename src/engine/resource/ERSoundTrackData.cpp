#include "engine/resource/ERSoundTrackData.h"
#include "base/core/EDataHeader.h"
#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "base/core/EFile.h"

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

ERSoundTrackData::ERSoundTrackData() : mInstructions(eastl::allocator())
{
}

ERSoundTrackData::~ERSoundTrackData()
{
}

#ifdef NON_MATCHING
// 15 of 79 words differ, around the new element resize inserts: the game reads mpEnd again as if
// something had been stored, but stores nothing into the element. Tried: a plain word, bytes,
// halves and bit-fields, each with and without an empty constructor (23 words).
// 'STRD' version 1: the instructions, as many as fill the header's size.
void ERSoundTrackData::Load(EFile *file)
{
    if (!file)
        return;
    EDataHeader header;
    if (!header.Read(*file, 0x53545244, 1, 1))
        return;
    header.GetName();
    field_0x10_a = header.field_0x10;
    mInstructions.resize(header.field_0x10 / sizeof(SndInstruction));
    file->Read(mInstructions.begin(), header.field_0x10);
}
#endif
