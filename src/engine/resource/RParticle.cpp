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
