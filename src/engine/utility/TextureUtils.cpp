#include "engine/utility/TextureUtils.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ETexture.h"
#include "engine/manager/ETextureManager.h"
#include "engine/resource/ERTexture.h"

extern EGraphics *_pGfx;

// The game's own memcpy (0x463750), inlined.
inline void *CopyWordsOrBytes(void *to, const void *from, u32 count)
{
    if (count) {
        if ((((u32)to | (u32)from | count) & 3) == 0) {
            count >>= 2;
            u32 *t = (u32 *)to;
            const u32 *f = (const u32 *)from;
            do {
                *t++ = *f++;
            } while (--count);
        } else {
            u8 *t = (u8 *)to;
            const u8 *f = (const u8 *)from;
            do {
                *t++ = *f++;
            } while (--count);
        }
    }
    return to;
}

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
