#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "engine/resource/EResourceRefInline.h"
#include "engine/manager/EAudioSampleManager.h"
#include "engine/resource/ERSoundEvent.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "engine/manager/ESoundTrackDataManager.h"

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

ERSoundEvent::ERSoundEvent()
    : field_0x14(0), mType(0), field_0x16_b(0), field_0x16_c(0), field_0x16_d(0), field_0x16_e(0),
      field_0x16_f(0), field_0x18_a(0), field_0x18_b(0), field_0x18_c(0), field_0x1a(0), field_0x1b(0),
      field_0x1c(0), field_0x2c(0)
{
}

ERSoundEvent::~ERSoundEvent()
{
    if (field_0x2c) {
        field_0x2c->DelRef();
        field_0x2c = 0;
    }
}

void ERSoundEvent::AddRefSoundsEffects()
{
    int hits = mHits.mCount;
    for (int i = 0; i < hits; i++) {
        SndEvtHit &hit = mHits[i];
        int samples = hit.mCount;
        for (int j = 0; j < samples; j++) {
            if (hit[j].mSampleID)
                _pAudiosampleman->AddRef(hit[j].mSampleID, 0, 0);
        }
    }
}

// BUG: a hit with four or more samples ends the walk, so it and every later hit keep their
// references. AddRefSoundsEffects has no such limit.
void ERSoundEvent::DelRefSoundsEffectsAsync()
{
    int hits = mHits.mCount;
    for (int i = 0; i < hits; i++) {
        SndEvtHit &hit = mHits[i];
        int samples = hit.mCount;
        if (samples >= 4)
            return;
        for (int j = 0; j < samples; j++) {
            if (hit[j].mSampleID)
                _pAudiosampleman->DelRefAsync(hit[j].mSampleID, 1);
        }
    }
}

// 'SEVT' version 1. Each number takes a byte or more in the file, whatever its width here.
void ERSoundEvent::Load(EFile *file)
{
    if (!file)
        return;
    EDataHeader header;
    if (!header.Read(*file, 0x53455654, 1, 1))
        return;
    header.GetName();
    field_0x10_a = header.field_0x10;
    u8 value;
    char hasSamples;
    u8 unused;
    u32 hits;
    u32 samples;
    u32 soundtrack;
    file->Read(&value, 1);
    mType = value;
    file->Read(&hasSamples, 1);
    if (hasSamples) {
        file->Read(&value, 1);
        field_0x16_b = value;
        file->Read(&value, 1);
        field_0x16_d = value;
        file->Read(&value, 1);
        field_0x16_e = value;
        file->Read(&unused, 1);
        file->Read(&field_0x14, 2);
        file->Read(&value, 1);
        field_0x18_a = value;
        file->Read(&value, 1);
        field_0x16_c = value;
        file->Read(&value, 1);
        field_0x18_b = value;
        file->Read(&value, 1);
        field_0x16_f = value;
        file->Read(&field_0x1a, 1);
        file->Read(&field_0x1b, 1);
        file->Read(&field_0x1c, 1);
        file->Read(&hits, 4);
        mHits.SetSize(hits, 0);
        for (u32 i = 0; i < hits; i++) {
            SndEvtHit &hit = mHits[i];
            file->Read(&samples, 4);
            hit.SetSize(samples, 0);
            for (u32 j = 0; j < samples; j++)
                file->Read(&hit[j], sizeof(SndEvtHitPatch));
        }
        file->Read(&soundtrack, 4);
        field_0x2c = g_soundtrackdataman.AddRef(soundtrack, 0, 0);
    }
}
