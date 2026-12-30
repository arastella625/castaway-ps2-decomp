#include "engine/graphics/ETexture.h"
#include "common/StringFunctions.h"
#include "engine/manager/ETextureManager.h"

#pragma implementation "engine/graphics/ETexture.h"

// Textures live in the texture manager's pool.
inline void ETexture::operator delete(void *block)
{
    _textureman.Free(block);
}

void ETexture::Select(int stage)
{
}

bool ETexture::Lock()
{
    return true;
}

void ETexture::Unlock()
{
}

void ETexture::Invalidate()
{
}

void ETexture::DisableMipmapping()
{
}

void *ETexture::UpdateMipLevel(int level, int &a, int &b)
{
    return 0;
}

void *ETexture::UpdatePalette()
{
    return 0;
}

void *ETexture::UpdatePaletteDeswizzled()
{
    return UpdatePalette();
}

void ETexture::ClearTileFlags()
{
    mDef.mFlags &= ~3;
}

void ETexture::ClearSwizzleFlag()
{
    mDef.mFlags &= ~0x80;
}

void ETexture::SetSwizzleFlag()
{
    mDef.mFlags |= 0x80;
}

// Wii: the base class's test hook only prints; its arguments are unused on both builds.
void ETexture::Test1(int a, int b, int c, int d)
{
    Printf("base test\n");
}

ETexture::ETexture()
{
    mMagic = 0x900DBEEF;
}

ETexture::~ETexture()
{
    mMagic = 0xDEADBEEF;
}

bool ETexture::Create(const ETextureDef &def)
{
    mDef = def;
    return true;
}

void ETexture::Validate()
{
}
