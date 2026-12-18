#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "engine/resource/FlashBigFile.h"
#include "engine/resource/ERFlash.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERFlash::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERFlash::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERFlash::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERFlash::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERFlash::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *ERFlash::operator new(unsigned int size)
{
    return _flashman.Alloc(size, 8);
}

void *ERFlash::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERFlash::New()
{
    return new ERFlash;
}

void ERFlash::Construct(ERFlash *object)
{
    new (object) ERFlash;
}

void ERFlash::Destruct(ERFlash *object)
{
    object->ERFlash::~ERFlash();
}

ERFlash::ERFlash() : mBigFile(0)
{
}

ERFlash::~ERFlash()
{
    Deallocate();
}

inline void ERFlash::DeallocateInline()
{
    if (mBigFile) {
        delete mBigFile;
        mBigFile = 0;
    }
}

void ERFlash::Deallocate()
{
    DeallocateInline();
}

// 'FLSH' version 3: a whole BIG archive.
void ERFlash::Load(EFile *file, u32 id)
{
    DeallocateInline();
    EDataHeader header;
    if (!header.Read(*file, 0x464C5348, 3, 3))
        return;
    header.GetName();
    field_0x10_a = header.field_0x10;
    mBigFile = new FlashBigFile;
    mBigFile->LoadFiles(file);
}

FlashBigFile *ERFlash::GetFlashBigData()
{
    mManager->Detach(this);
    FlashBigFile *bigFile = mBigFile;
    mBigFile = 0;
    return bigFile;
}
