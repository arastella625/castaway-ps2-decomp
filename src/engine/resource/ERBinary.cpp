#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "engine/manager/EBinaryManager.h"
#include "engine/resource/ERBinary.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERBinary::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERBinary::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERBinary::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERBinary::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERBinary::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *ERBinary::New()
{
    return new ERBinary;
}

void ERBinary::Construct(ERBinary *object)
{
    new (object) ERBinary;
}

void ERBinary::Destruct(ERBinary *object)
{
    object->ERBinary::~ERBinary();
}

ERBinary::ERBinary() : mData(0), mSize(0)
{
}

ERBinary::~ERBinary()
{
    Deallocate();
}

inline void ERBinary::DeallocateInline()
{
    _binaryman.Free(mData);
    mData = 0;
    mSize = 0;
}

void ERBinary::Deallocate()
{
    DeallocateInline();
}

// 'BINR' version 6: the header's size, then the bytes.
void ERBinary::Load(EFile *file, u32 id)
{
    DeallocateInline();
    EDataHeader header;
    if (!header.Read(*file, 0x42494E52, 6, 6))
        return;
    header.GetName();
    u32 size = header.field_0x10;
    field_0x10_a = size;
    mData = _binaryman.Alloc(size, 8);
    mSize = header.field_0x10;
    file->Read(mData, mSize);
}
