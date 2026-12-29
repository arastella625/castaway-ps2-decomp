#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "engine/resource/EResourceRefInline.h"
#include "engine/resource/ERTexture.h"
#include "engine/manager/ETextureManager.h"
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

REffectsEmitter::REffectsEmitter() : mData(0), mBlock(0), mTexture(0), mFlags(0)
{
}

REffectsEmitter::~REffectsEmitter()
{
    Deallocate();
}

inline void REffectsEmitter::DeallocateInline()
{
    DelRefSubResources();
    if (mBlock) {
        MainHeap()->Free(mBlock);
        if (mFlags & 2)
            MainHeap()->Free(mData);
        mData = 0;
        mBlock = 0;
    }
}

void REffectsEmitter::Deallocate()
{
    DeallocateInline();
}

void REffectsEmitter::DelRefSubResources()
{
    if (mTexture) {
        mTexture->DelRef();
        mTexture = 0;
    }
}

void REffectsEmitter::AddRefSubResources()
{
    mTexture = 0;
    if (mData && mData->mTextureID)
        mTexture = (ERTexture *)_textureman.AddRef(mData->mTextureID, 0, 0);
}

int REffectsEmitter::TryIncrementSubResources()
{
    if (mData && mData->mTextureID) {
        EResource *texture;
        if (!_textureman.TryIncrementResource(mData->mTextureID, &texture))
            return 0;
        mTexture = (ERTexture *)texture;
    }
    return 1;
}

void REffectsEmitter::Load(EFile *file)
{
    DeallocateInline();
    if (file) {
        EDataHeader header;
        if (!header.Read(*file, 'EEMT', 2, 3)) {
            OldLoad(file);
            return;
        }
        header.GetName();
        field_0x10_a = header.field_0x10;
        u32 size = header.field_0x10 >? 0x190;
        mBlock = MainHeap()->MallocAlignedWrapper(size, 0x40, 0, 0);
        mData = (EffectsEmitterData *)((u8 *)mBlock + 0xC0);
        file->Read(mBlock, header.field_0x10);
        AddRefSubResources();
        if (header.field_0x4 == 2)
            mData->field_0xc0 = 0.0f;
    }
}

void REffectsEmitter::Refresh(EFile *file)
{
    if (file) {
        DeallocateInline();
        Load(file);
        mFlags |= 1;
    }
}
