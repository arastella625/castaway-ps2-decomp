#include "game/cas/SkinCompositor.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ETextureDef.h"

// The Wii version also sets mFlags to 0x80 in the definition; PS2 keeps the constructor's 0.
// The two stores that repeat the constructor's values are the Wii's too; they put the name's
// store ahead of the constant stores here.
void SkinCompositor::InitScratchpadTextures(u16 size)
{
    Reset(size);
    ETextureDef def;
    def.mName = "*skincompositor*";
    def.mHeight = size;
    def.mWidth = size;
    def.mBitsPerPixel = 0x20;
    def.field_0x18 = 1;
    if (!mTexture)
        mTexture = _pGfx->CreateTexture(def);
    if (!mBuffer)
        mBuffer = new u8[size * size];
}
