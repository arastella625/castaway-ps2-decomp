#include "engine/graphics/EFontData.h"
#include "common/eastl.h"

EStorable *EFontCharacter::New()
{
    return new EFontCharacter;
}

void EFontCharacter::Construct(EFontCharacter *object)
{
    new (object) EFontCharacter;
}

void EFontCharacter::Destruct(EFontCharacter *object)
{
    object->EFontCharacter::~EFontCharacter();
}

// SafeDelete is the key function, so the vtable is emitted here.
void EFontPage::SafeDelete()
{
    delete this;
}

const ETypeInfo *EFontPage::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EFontPage::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EFontPage::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EFontPage::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *EFontPage::New()
{
    return new EFontPage;
}

void EFontPage::Construct(EFontPage *object)
{
    new (object) EFontPage;
}

void EFontPage::Destruct(EFontPage *object)
{
    object->EFontPage::~EFontPage();
}

// SafeDelete is the key function, so the vtable is emitted here.
void EFontSize::SafeDelete()
{
    delete this;
}

const ETypeInfo *EFontSize::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EFontSize::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EFontSize::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EFontSize::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *EFontSize::New()
{
    return new EFontSize;
}

void EFontSize::Construct(EFontSize *object)
{
    new (object) EFontSize;
}

void EFontSize::Destruct(EFontSize *object)
{
    object->EFontSize::~EFontSize();
}

// SafeDelete is the key function, so the vtable is emitted here.
void EFontData::SafeDelete()
{
    delete this;
}

const ETypeInfo *EFontData::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EFontData::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EFontData::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EFontData::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *EFontData::New()
{
    return new EFontData;
}

void EFontData::Construct(EFontData *object)
{
    new (object) EFontData;
}

void EFontData::Destruct(EFontData *object)
{
    object->EFontData::~EFontData();
}
