#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ETexture.h"
#include "engine/graphics/ETextureDef.h"
#include "game/simulator/core2/ThumbnailLoader.h"

extern "C" void *memset(void *to, int value, u32 count);

// The picture of someone who has none: 32 rows of 32 pixels in two halves, colour 0 and colour
// 0xFF, that swap half way down.
ETexture *ThumbnailLoader::CreateEmptyThumbnail()
{
    ETextureDef def;
    def.mHeight = 0x20;
    def.mWidth = 0x20;
    def.mBitsPerPixel = 8;
    def.field_0x1b = 0x20;
    def.field_0x14 = 0x100;
    def.mFlags |= 0x800;
    def.field_0x19 = 2;
    def.field_0x18 = 0;
    def.mName = "*thumbnail2*";
    ETexture *texture = _pGfx->CreateTexture(def);
    texture->UpdateBegin(2);
    int pitch, rows;
    // First the rows, then the palette.
    u32 *data = (u32 *)texture->UpdateMipLevel(0, pitch, rows);
    int y, i;
    for (y = 0; y < 0x10; y++) {
        for (i = 0; i < 4; i++)
            data[i] = 0;
        for (i = 4; i < 8; i++)
            data[i] = 0xffffffff;
        data = (u32 *)((u8 *)data + pitch);
    }
    for (y = 0x10; y < 0x20; y++) {
        for (int i = 0; i < 4; i++)
            data[i] = 0xffffffff;
        for (int i = 4; i < 8; i++)
            data[i] = 0;
        data = (u32 *)((u8 *)data + pitch);
    }
    data = (u32 *)texture->UpdatePalette();
    memset(data, 0x55, 0x400);
    data[0] = 0xff;
    data[0xff] = 0xff0000;
    texture->UpdateEnd();
    return texture;
}
