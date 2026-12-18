#include "engine/resource/ERAmbientScore.h"
#include "base/core/EFile.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERAmbientScore::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERAmbientScore::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERAmbientScore::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERAmbientScore::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERAmbientScore::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}
void ERAmbientScore::Refresh(EFile *file)
{
    if (file) {
        Load(file, 0);
    }
}

EStorable *ERAmbientScore::New()
{
    return new ERAmbientScore;
}

void ERAmbientScore::Construct(ERAmbientScore *object)
{
    new (object) ERAmbientScore;
}

void ERAmbientScore::Destruct(ERAmbientScore *object)
{
    object->ERAmbientScore::~ERAmbientScore();
}

ERAmbientScore::ERAmbientScore()
    : mSounds(eastl::allocator())
{
    field_0x14 = 0;
    field_0x18 = 0;
    field_0x1c = 0;
    field_0x24 = 0;
    field_0x20 = 0;
    field_0x28 = 0;
    field_0x29 = 0;
    field_0x2a = 0;
}

ERAmbientScore::~ERAmbientScore()
{
    if (field_0x20)
        delete[] field_0x20;
}

void ERAmbientSound::Load(EFile *file)
{
    u32 count = 0;
    file->Read(&count, 4);
    file->Read(&field_0x0, 4);
    file->Read(&field_0x4, 4);
    file->Read(&field_0x8, 4);
    file->Read(&field_0xc, 4);
    file->Read(&field_0x10, 4);
    file->Read(&field_0x14, 4);
    file->Read(&field_0x18, 1);
    file->Read(&field_0x19, 1);
    file->Read(&field_0x1a, 1);
    file->Read(&field_0x1b, 1);
    file->Read(&field_0x1c, 1);
    file->Read(&field_0x1d, 1);
    file->Read(&field_0x1e, 1);
    file->Read(&field_0x1f, 1);
    file->Read(&field_0x20, 1);
    file->Read(&field_0x21, 1);
    field_0x24.resize(count);
    for (int i = 0; i < (int)count; i++)
        file->Read(&field_0x24[i], 4);
}

void ERAmbientScore::Load(EFile *file, u32)
{
    file->Read(&field_0x14, 4);
    file->Read(&field_0x18, 4);
    file->Read(&field_0x1c, 4);
    u32 size = 0;
    file->Read(&size, 4);
    field_0x20 = new char[size];
    file->Read(field_0x20, size);
    file->Read(&field_0x24, 4);
    file->Read(&field_0x28, 1);
    file->Read(&field_0x29, 1);
    file->Read(&field_0x2a, 1);
    u32 count = 0;
    file->Read(&count, 4);
    mSounds.resize(count);
    for (int i = 0; i < (int)count; i++)
        mSounds[i].Load(file);
}
