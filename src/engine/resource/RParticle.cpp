#include "common/StringFunctions.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "engine/resource/EResourceRefInline.h"
#include "engine/manager/EModelManager.h"
#include "engine/manager/EShaderManager.h"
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

RParticle::RParticle() : mData(0), mEntryCount(0)
{
    for (int i = 0; i < 8; i++)
        mResources[i] = 0;
}

RParticle::~RParticle()
{
    Deallocate();
}

void RParticle::Deallocate()
{
    DelRefSubResources();
    _particleman.Free(mData);
    mData = 0;
}

// Puts each entry's id back where its pointer was.
void RParticle::DelRefSubResources()
{
    if (mData) {
        ParticleData *data = mData;
        for (int i = 0; i < mEntryCount; i++) {
            EResource **slot = &mResources[i];
            ParticleEntry *entry = &data->mEntries[i];
            if (*slot) {
                EResource *resource = entry->mResource;
                u32 id = resource->field_0x8;
                resource->DelRef();
                *slot = 0;
                entry->mID = id;
            }
        }
    }
}

void RParticle::AddRefSubResources()
{
    ParticleData *data = mData;
    if (data) {
        if (data->mFlags & 0x200000) {
            mResources[0] = _modelman.AddRef(data->mEntries[0].mID, 0, 0);
            data->mEntries[0].mResource = mResources[0];
        } else if (data->mFlags & 0x2000000) {
            for (int i = 0; i < mEntryCount; i++) {
                mResources[i] = _modelman.AddRef(data->mEntries[i].mID, 0, 0);
                data->mEntries[i].mResource = mResources[i];
            }
        } else {
            mResources[0] = _shaderman.AddRef(data->mEntries[0].mID, 0, 0);
            data->mEntries[0].mResource = mResources[0];
        }
    }
}

#ifdef NON_MATCHING
// 23 of 112 words differ, all from the saved registers: the game has `this` in s2, the counter in
// s3 and the two walking pointers in s0 and s1; ours has the counter in s0. Tried: the counters
// declared outside or shared, while loops, continue instead of the block, named slot and entry
// pointers, a named resource, mData read again.
// Takes every resource without loading any. When one of a model per entry is missing, gives back
// the ones before it.
int RParticle::TryIncrementSubResources()
{
    ParticleData *data = mData;
    if (data) {
        if (data->mFlags & 0x200000) {
            if (!_modelman.TryIncrementResource(data->mEntries[0].mID, &mResources[0]))
                return 0;
            data->mEntries[0].mResource = mResources[0];
        } else if (data->mFlags & 0x2000000) {
            for (int i = 0; i < mEntryCount; i++) {
                if (!_modelman.TryIncrementResource(data->mEntries[i].mID, &mResources[i])) {
                    for (int j = i - 1; j >= 0; j--) {
                        mResources[j]->DelRef();
                        mResources[j] = 0;
                    }
                    return 0;
                }
            }
            for (int i = 0; i < mEntryCount; i++)
                data->mEntries[i].mResource = mResources[i];
        } else {
            if (!_shaderman.TryIncrementResource(data->mEntries[0].mID, &mResources[0]))
                return 0;
            data->mEntries[0].mResource = mResources[0];
        }
    }
    return 1;
}
#endif

// Reads the description again and puts the resources it already holds back into it.
void RParticle::Refresh(EFile *file)
{
    if (file) {
        ParticleData *data = mData;
        EDataHeader header;
        if (header.Read(*file, 0x50415254, 0xE, 0xE)) { // 'PART'
            field_0x10_a = header.field_0x10;
            file->Read(mData, header.field_0x10);
        } else {
            // Without a header there is a name first.
            struct {
                u8 pad_0x0[0x10];
                u32 mSize; // 0x10
            } old;
            file->Read(&old, sizeof(old));
            char *buffer = (char *)MainHeap()->MallocWrapper(old.mSize, 0);
            file->Read(buffer, old.mSize);
            u32 nameSize = strlen(buffer) + 1;
            u32 size = old.mSize - nameSize;
            field_0x10_a = size;
            memcpy(mData, buffer + nameSize, size);
            MainHeap()->Free(buffer);
        }
        for (int i = 0; i < mEntryCount; i++)
            data->mEntries[i].mResource = mResources[i];
    }
}
