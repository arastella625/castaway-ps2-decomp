#include "engine/resource/ERTexture.h"

void ERTexture::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERTexture::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERTexture::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERTexture::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERTexture::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

// Wii: a texture is unsafe to delete while the renderer's two current textures include it. The
// PS2 build keeps only the early test: the loop over the renderer's textures is gone, leaving
// two paths that both return true.
bool ERTexture::IsSafeToDelete()
{
    if (mTexture == 0 || _pRend == 0) {
        return true;
    }
    return true;
}