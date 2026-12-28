#include "engine/utility/TextureUtils.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ETexture.h"
#include "engine/manager/ETextureManager.h"
#include "engine/resource/ERTexture.h"

extern EGraphics *_pGfx;

inline u8 Grey(u8 red, u8 green, u8 blue)
{
    return (int)(red * 0.299f + green * 0.587f + blue * 0.114f);
}

// Copies a texture resource into an existing texture, whatever the two depths are.
bool TextureUtils::LoadTexture(u32 id, ETexture *to, f32 *scale)
{
    if (!id || !to)
        return false;
    bool result = false;
    ERTexture *resource = (ERTexture *)_textureman.AddRef(id, 0, 0);
    if (!resource)
        return false;
    if (!resource->mTexture)
        return false;
    if (resource->mTexture == to) {
        resource->DelRef();
        return false;
    }
    if (resource->mTexture->mDef.mBitsPerPixel == 32 && to->mDef.mBitsPerPixel == 32)
        result = CopyTexture32To32(resource->mTexture, to, scale);
    else if (resource->mTexture->mDef.mBitsPerPixel == 8 && to->mDef.mBitsPerPixel == 32)
        result = CopyTexture8To32(resource->mTexture, to, scale);
    else if (resource->mTexture->mDef.mBitsPerPixel == 32 && to->mDef.mBitsPerPixel == 8)
        result = CopyTexture32To8(resource->mTexture, to);
    else if (resource->mTexture->mDef.mBitsPerPixel == 8 && to->mDef.mBitsPerPixel == 8)
        result = CopyTexture8To8(resource->mTexture, to);
    resource->DelRef();
    return result;
}

ETexture *TextureUtils::CreateTexture8(char *name, u16 height, u16 width, const u32 *palette)
{
    ETextureDef def;
    def.mHeight = height;
    def.mWidth = width;
    def.mName = name;
    def.mBitsPerPixel = 8;
    def.field_0x14 = 0x100;
    def.field_0x19 = 2;
    def.field_0x1b = 32;
    def.mFlags = 0x800;
    def.field_0x18 = 0;
    ETexture *texture = _pGfx->CreateTexture(def);
    if (palette) {
        bool swizzled = PrepareTextureForUpdateBegin(texture);
        texture->UpdateBegin(0);
        int a, b;
        texture->UpdateMipLevel(0, a, b);
        void *entries = texture->UpdatePalette();
        CopyWordsOrBytes(entries, palette, texture->mDef.field_0x14 * (texture->mDef.field_0x1b >> 3));
        texture->UpdateEnd();
        PostUpdateEnd(texture, swizzled);
    }
    return texture;
}

bool TextureUtils::CopyTexture8To8(ETexture *from, ETexture *to)
{
    if (!from || !to || from->mDef.field_0x18 == 0x8F || to->mDef.field_0x18 == 0x8F
        || from->mDef.mBitsPerPixel != 8 || to->mDef.mBitsPerPixel != 8)
        return false;
    bool fromSwizzled = PrepareTextureForUpdateBegin(from);
    bool toSwizzled = PrepareTextureForUpdateBegin(to);
    u32 width = from->mDef.mWidth;
    u32 height = from->mDef.mHeight;
    u32 toWidth = to->mDef.mWidth;
    int a, b;
    from->UpdateBegin(1);
    u8 *source = (u8 *)from->UpdateMipLevel(0, a, b);
    to->UpdateBegin(2);
    u8 *dest = (u8 *)to->UpdateMipLevel(0, a, b);
    for (u32 y = 0; y < height; y++)
        CopyWordsOrBytes(dest + y * toWidth, source + y * width, width);
    void *fromPalette = from->UpdatePalette();
    void *toPalette = to->UpdatePalette();
    CopyWordsOrBytes(toPalette, fromPalette, from->mDef.field_0x14 * (from->mDef.field_0x1b >> 3));
    to->UpdateEnd();
    PostUpdateEnd(to, toSwizzled);
    from->UpdateEnd();
    PostUpdateEnd(from, fromSwizzled);
    return true;
}

bool TextureUtils::CopyTexture32To32Half(ETexture *from, ETexture *to, u8 minAlpha, u32 background)
{
    if (!from || !to || from->mDef.field_0x18 == 0x8F || to->mDef.field_0x18 == 0x8F
        || from->mDef.mBitsPerPixel != 32 || to->mDef.mBitsPerPixel != 32
        || from->mDef.mWidth != to->mDef.mWidth * 2 || from->mDef.mHeight != to->mDef.mHeight * 2)
        return false;
    int count = 0;
    bool fromSwizzled = PrepareTextureForUpdateBegin(from);
    bool toSwizzled = PrepareTextureForUpdateBegin(to);
    u32 fromHeight = from->mDef.mHeight; // the game slips here: a row is mWidth long
    u32 width = to->mDef.mWidth;
    u32 height = to->mDef.mHeight;
    int a, b;
    from->UpdateBegin(1);
    to->UpdateBegin(2);
    u32 *source = (u32 *)from->UpdateMipLevel(0, a, b);
    u32 *dest = (u32 *)to->UpdateMipLevel(0, a, b);
    for (u32 y = 0; y < height; y++) {
        u32 *upper = source + y * 2 * fromHeight;
        u32 *lower = source + (y * 2 + 1) * fromHeight;
        for (u32 x = 0; x < width; x++) {
            u32 p0 = upper[x * 2];
            u32 p1 = upper[x * 2 + 1];
            u32 p2 = lower[x * 2];
            u32 p3 = lower[x * 2 + 1];
            u32 red = ((p0 & 0xFF) + (p1 & 0xFF) + (p2 & 0xFF) + (p3 & 0xFF));
            u32 green = (((p0 & 0xFF00) >> 8) + ((p1 & 0xFF00) >> 8) + ((p2 & 0xFF00) >> 8) + ((p3 & 0xFF00) >> 8));
            u32 blue = (((p0 & 0xFF0000) >> 16) + ((p1 & 0xFF0000) >> 16) + ((p2 & 0xFF0000) >> 16) + ((p3 & 0xFF0000) >> 16));
            u32 alpha = (((p0 & 0xFF000000) >> 24) + ((p1 & 0xFF000000) >> 24) + ((p2 & 0xFF000000) >> 24) + ((p3 & 0xFF000000) >> 24));
            u32 color = (red >> 2) | (green >> 2) << 8 | (blue >> 2) << 16 | (alpha >> 2) << 24;
            dest[count] = ((color & 0xFF000000) >> 24) < minAlpha ? background : color;
            count++;
        }
    }
    to->UpdateEnd();
    PostUpdateEnd(to, toSwizzled);
    from->UpdateEnd();
    PostUpdateEnd(from, fromSwizzled);
    return true;
}

void TextureUtils::VerticalFlip(ETexture *texture)
{
    if (!texture)
        return;
    bool swizzled = PrepareTextureForUpdateBegin(texture);
    int a, b;
    texture->UpdateBegin(0);
    u8 *top = (u8 *)texture->UpdateMipLevel(0, a, b);
    u32 pitch = texture->mDef.mWidth * texture->mDef.mBitsPerPixel / 8u;
    u8 *row = (u8 *)MainHeap()->MallocWrapper(pitch, 0);
    u8 *upper = top;
    u8 *bottom = (u8 *)((texture->mDef.mHeight - 1) * pitch + (u32)top);
    int count = texture->mDef.mHeight >> 1;
    while (count--) {
        CopyWordsOrBytes(row, upper, pitch);
        CopyWordsOrBytes(upper, bottom, pitch);
        CopyWordsOrBytes(bottom, row, pitch);
        upper += pitch;
        bottom -= pitch;
    }
    MainHeap()->Free(row);
    texture->UpdateEnd();
    PostUpdateEnd(texture, swizzled);
}

void TextureUtils::MakeTextureSepiaTone(ETexture *texture)
{
    if (!texture)
        return;
    u8 from[4];
    u8 to[4];
    u8 color8;
    u16 color16;
    int a, b;
    bool swizzled = PrepareTextureForUpdateBegin(texture);
    texture->UpdateBegin(0);
    u8 *pixels = (u8 *)texture->UpdateMipLevel(0, a, b);
    u32 height = texture->mDef.mHeight;
    u32 width = texture->mDef.mWidth;
    int depth = texture->mDef.mBitsPerPixel;
    for (u32 y = 0; y < height; y++) {
        for (u32 x = 0; x < width; x++) {
            u32 index = y * width + x;
            if (depth == 8) {
                u8 *pixel = pixels + index;
                ColorToArray8(*pixel, from);
                ConvertColorArrayToSepia(from, to);
                ArrayToColor8(to, &color8);
                *pixel = color8;
            } else if (depth == 16) {
                u16 *pixel = (u16 *)(index * 2 + (u32)pixels);
                ColorToArray16(*pixel, from);
                ConvertColorArrayToSepia(from, to);
                ArrayToColor16(to, &color16);
                *pixel = color16;
            } else if (depth == 32) {
                u32 *pixel = (u32 *)(index * 4 + (u32)pixels);
                ColorToArray32(*pixel, from);
                ConvertColorArrayToSepia(from, to);
                ArrayToColor32(to, pixel);
            }
        }
    }
    texture->UpdateEnd();
    PostUpdateEnd(texture, swizzled);
}

void TextureUtils::ConvertColorArrayToSepia(const u8 *from, u8 *to)
{
    u8 grey = Grey(from[0], from[1], from[2]);
    to[0] = grey < 0xCF ? grey + 0x31 : 0xFF;
    to[1] = grey < 14 ? 0 : grey - 14;
    to[2] = grey < 56 ? 0 : grey - 56;
    to[3] = from[3];
}

// A swizzled texture is marked plain while the CPU writes to it. Returns whether it was.
bool TextureUtils::PrepareTextureForUpdateBegin(ETexture *texture)
{
    if (!texture)
        return false;
    bool swizzled = false;
    if (texture->mDef.mFlags & 0x80) {
        swizzled = true;
        texture->ClearSwizzleFlag();
    }
    return swizzled;
}

void TextureUtils::PostUpdateEnd(ETexture *texture, bool swizzled)
{
    if (texture && swizzled)
        texture->SetSwizzleFlag();
}

#ifdef NON_MATCHING
// Alpha runs to 0x80 on PS2. Without mixAlpha the result is opaque.
// 9 of 56 words differ, all the choice of register for rest and for each sum before its shift.
// Tried: one expression per channel, an inline per channel, sums in their own variables, u8
// channels, and the operands in named locals.
u32 TextureUtils::BlendPixels32(u32 under, u32 over, bool mixAlpha)
{
    u32 alpha = over >> 24;
    switch (alpha) {
    case 0:
        return under;
    case 0x80:
        return over;
    }
    u32 rest = 0x80 - alpha;
    u32 a, b;
    a = alpha * (over & 0xFF);
    b = rest * (under & 0xFF);
    u32 red = (a + b) >> 7;
    red &= 0xFF;
    a = alpha * ((over & 0xFF00) >> 8);
    b = rest * ((under & 0xFF00) >> 8);
    u32 green = (a + b) >> 7;
    green &= 0xFF;
    a = alpha * ((over & 0xFF0000) >> 16);
    b = rest * ((under & 0xFF0000) >> 16);
    u32 blue = (a + b) >> 7;
    blue &= 0xFF;
    if (mixAlpha)
        a = alpha << 24 | blue << 16 | green << 8 | red;
    else
        a = 0x80000000 | blue << 16 | green << 8 | red;
    return a;
}
#endif
