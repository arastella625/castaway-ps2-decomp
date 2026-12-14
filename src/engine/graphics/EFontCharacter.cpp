#include "engine/graphics/EFontData.h"

// EFontCharacter's key function and type accessors are kept apart from its New and Construct
// (EFontData.cpp): those inline the constructor's vtable store, and the rebuild links such a
// reference only when the vtable is emitted by another object.

// SafeDelete is the key function, so the vtable is emitted here.
void EFontCharacter::SafeDelete()
{
    delete this;
}

const ETypeInfo *EFontCharacter::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EFontCharacter::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EFontCharacter::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EFontCharacter::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}
