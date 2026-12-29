#include "game/cas/SkinCompositor.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ETexture.h"
#include "engine/graphics/ETextureDef.h"
#include "engine/resource/ERTexture.h"
#include "engine/utility/TextureUtils.h"
#include "game/cas/CasSimDescription.h"

// The skin maps' sizes in units of 128 pixels, in play and in Create-a-Sim.
extern u16 gSimPartsMapSizeMultiplier_Game;
extern u16 gSimPartsMapSizeMultiplier_CAS;

SkinCompositor::SkinCompositor()
    : mTexture(0), mPixels(0), mBuffer(0), mTarget(0), field_0x10(0), mSize(0x100), mLocation(0),
      mPalettized(0), mForGame(0)
{
    Reset(0);
}

SkinCompositor::~SkinCompositor()
{
    Reset(0);
}

void SkinCompositor::CreateSkinQuadrantHiRes(ERTexture *target, u8 location, CasSimDescription &description)
{
    CreateSkin(target, location, description, false);
}

void SkinCompositor::CreateSkin(ERTexture *target, u8 location, CasSimDescription &description,
                                bool forGame)
{
    mTarget = target;
    mLocation = location;
    mForGame = forGame;
    InitScratchpadTextures(
        (forGame ? gSimPartsMapSizeMultiplier_Game : gSimPartsMapSizeMultiplier_CAS) << 7);
    InitSkinTexture();
    LoadAllTextureLayers(description);
    FinalizeSkinTexture();
}

void SkinCompositor::InitSkinTexture()
{
    mSize = (mForGame ? gSimPartsMapSizeMultiplier_Game : gSimPartsMapSizeMultiplier_CAS) << 7;
    ETexture *texture = mTarget->mTexture;
    mPalettized = false;
    if (texture->mDef.field_0x19)
        mPalettized = true;
}

void SkinCompositor::FinalizeSkinTexture()
{
    if (mPalettized)
        TextureUtils::CopyTexture32To8(mTexture, mTarget->mTexture);
    else
        TextureUtils::CopyTexture32To32(mTexture, mTarget->mTexture, 0);
}

// Puts the mask's top three bits in the pixels' alpha, which the shader reads as shine.
void SkinCompositor::GetFinalReflectionMask()
{
    for (u16 y = 0; y < mSize; y++) {
        int row = y * mSize;
        for (u16 x = 0; x < mSize; x++) {
            u8 color[4];
            int index = row + x;
            TextureUtils::ColorToArray32(mPixels[index], color);
            color[3] = mBuffer[index] & 0xe0;
            TextureUtils::ArrayToColor32(color, &mPixels[index]);
        }
    }
}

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

// Frees the scratch texture unless it already has the size, and the byte buffer. BUG: the buffer
// is kept when size * size is 4, which looks like a pointer's size compared with the buffer's.
void SkinCompositor::Reset(u16 size)
{
    if (mTexture && (!size || mTexture->mDef.mWidth != size || mTexture->mDef.mHeight != size)) {
        do {
            if (mTexture) {
                bool flush = _pGfx->NeedFlushToDestroy(mTexture);
                _pGfx->Destroy(mTexture);
                if (flush)
                    _pGfx->Flush();
                mTexture = 0;
            }
        } while (0);
    }
    if (mBuffer && (!size || size * size != sizeof(mBuffer))) {
        delete[] mBuffer;
        mBuffer = 0;
    }
}

// The skin of the part first, or black without one; then the tattoos and the clothes over it.
void SkinCompositor::LoadAllTextureLayers(const CasSimDescription &description)
{
    field_0x10 = description.GetSkinTextureID((Sim::eSimPartsMapLocation)mLocation, mForGame);
    int width = 0;
    int height = 0;
    if (field_0x10 == 0) {
        bool swizzled = TextureUtils::PrepareTextureForUpdateBegin(mTexture);
        mTexture->UpdateBegin(2);
        void *pixels = mTexture->UpdateMipLevel(0, width, height);
        memset(pixels, 0, mSize * mSize * 4);
        mTexture->UpdateEnd();
        TextureUtils::PostUpdateEnd(mTexture, swizzled);
    } else {
        TextureUtils::LoadTexture(field_0x10, mTexture, 0);
    }
    bool swizzled = TextureUtils::PrepareTextureForUpdateBegin(mTexture);
    mTexture->UpdateBegin(0);
    mPixels = (u32 *)mTexture->UpdateMipLevel(0, width, height);
    memset(mBuffer, TextureUtils::s_fullAlphaValue, mSize * mSize);
    TextureBlendInfo layers[16];
    u32 count = description.GetTattooTextureInfo((Sim::eSimPartsMapLocation)mLocation, layers, mForGame);
    TextureBlendInfo *layer = layers;
    for (u32 i = 0; i < count; i++, layer++) {
        if (layer->textureID)
            BlendTexture(*layer);
    }
    u32 count2 = description.GetClothingTextureInfo((Sim::eSimPartsMapLocation)mLocation, layers, mForGame);
    layer = layers;
    for (u32 i = 0; i < count2; i++, layer++) {
        if (layer->textureID && layer->textureID != layer->reflectionMaskID)
            BlendTexture(*layer);
    }
    GetFinalReflectionMask();
    mTexture->UpdateEnd();
    TextureUtils::PostUpdateEnd(mTexture, swizzled);
    mPixels = 0;
}

static inline u32 GetXSize(const ETexture *texture)
{
    return texture->mDef.mWidth;
}

static inline u32 GetYSize(const ETexture *texture)
{
    return texture->mDef.mHeight;
}

static inline u8 GetPaletteFormat(const ETexture *texture)
{
    return texture->mDef.field_0x19;
}

static inline u8 GetBitsPerImagePixel(const ETexture *texture)
{
    return texture->mDef.mBitsPerPixel;
}

// Blends one tattoo or piece of clothing into the skin, and its reflection mask into the byte
// buffer. Without a mask the layer's own alpha goes there, or full alpha for a layered part.
void SkinCompositor::BlendTexture(const TextureBlendInfo &info)
{
    TRect<u16> rect(info.rect);
    rect.left *= mForGame ? gSimPartsMapSizeMultiplier_Game : gSimPartsMapSizeMultiplier_CAS;
    rect.right *= mForGame ? gSimPartsMapSizeMultiplier_Game : gSimPartsMapSizeMultiplier_CAS;
    rect.top *= mForGame ? gSimPartsMapSizeMultiplier_Game : gSimPartsMapSizeMultiplier_CAS;
    rect.bottom *= mForGame ? gSimPartsMapSizeMultiplier_Game : gSimPartsMapSizeMultiplier_CAS;
    ERTexture *source = 0;
    ERTexture *mask = 0;
    u8 *maskPixels = 0;
    u32 *maskPalette = 0;
    u32 mapWidth = GetXSize(mTexture);
    u32 width = rect.Width();
    u32 height = rect.Height();
    u32 sourceWidth = 0;
    u32 sourceHeight = 0;
    u32 maskWidth = 0;
    u32 maskHeight = 0;
    bool palettized = false;
    bool maskPalettized = false;
    bool maskSwizzled = false;
    int a;
    int b;
    source = (ERTexture *)_textureman.AddRef(info.textureID, 0, 0);
    if (!source || !source->mTexture)
        return;
    if (GetPaletteFormat(source->mTexture))
        palettized = true;
    u32 bits = GetPaletteFormat(source->mTexture) ? GetBitsPerImagePixel(source->mTexture) : 32;
    sourceWidth = GetXSize(source->mTexture);
    sourceHeight = GetYSize(source->mTexture);
    if (width != sourceWidth || height != sourceHeight) {
        width = eastl::min((u32)rect.Width(), sourceWidth);
        height = eastl::min((u32)rect.Height(), sourceHeight);
    }
    if (info.reflectionMaskID) {
        mask = (ERTexture *)_textureman.AddRef(info.reflectionMaskID, 0, 0);
        if (!mask || !mask->mTexture) {
            source->DelRef();
            return;
        }
        if (GetPaletteFormat(mask->mTexture))
            maskPalettized = true;
        u32 maskBits = GetPaletteFormat(mask->mTexture) ? GetBitsPerImagePixel(mask->mTexture) : 32;
        maskWidth = GetXSize(mask->mTexture);
        maskHeight = GetYSize(mask->mTexture);
        if (maskWidth != sourceWidth || maskHeight != sourceHeight) {
            source->DelRef();
            mask->DelRef();
            return;
        }
        if (width != maskWidth || height != maskHeight) {
            width = eastl::min(width, maskWidth);
            height = eastl::min(height, maskHeight);
        }
        maskSwizzled = TextureUtils::PrepareTextureForUpdateBegin(mask->mTexture);
        mask->mTexture->UpdateBegin(1);
        maskPixels = (u8 *)mask->mTexture->UpdateMipLevel(0, a, b);
        maskPalette = (u32 *)mask->mTexture->UpdatePalette();
    } else {
        maskWidth = eastl::min(sourceWidth, (u32)mSize);
        maskHeight = eastl::min(sourceHeight, (u32)mSize);
    }
    bool swizzled;
    void *pixels;
    u32 *palette = 0;
    swizzled = TextureUtils::PrepareTextureForUpdateBegin(source->mTexture);
    source->mTexture->UpdateBegin(1);
    pixels = source->mTexture->UpdateMipLevel(0, a, b);
    if (palettized)
        palette = (u32 *)source->mTexture->UpdatePalette();
    for (u32 y = 0; y < height; y++) {
        u32 to = (y + rect.top) * mapWidth + rect.left;
        u32 from = y * sourceWidth;
        u32 fromMask = y * maskWidth;
        for (u32 x = 0; x < width; x++) {
            u32 color;
            u32 under;
            u8 alpha;
            if (palettized) {
                color = palette[((u8 *)pixels)[from + x]];
                under = mPixels[to + x];
                alpha = TextureUtils::GetAlpha(color);
            } else {
                color = ((u32 *)pixels)[from + x];
                under = mPixels[to + x];
                alpha = TextureUtils::GetAlpha(color);
            }
            if (alpha) {
                if (field_0x10 == 0)
                    mPixels[to + x] = color;
                else
                    mPixels[to + x] = TextureUtils::BlendPixels32(under, color, false);
            }
            if (info.reflectionMaskID) {
                if (maskPalettized)
                    alpha = TextureUtils::GetAlpha(maskPalette[maskPixels[fromMask + x]]);
                else
                    alpha = TextureUtils::GetAlpha(maskPixels[fromMask + x]);
                mBuffer[to + x] = alpha;
            } else if (info.layered) {
                mBuffer[to + x] = TextureUtils::s_fullAlphaValue;
            } else {
                mBuffer[to + x] = alpha;
            }
        }
    }
    if (info.reflectionMaskID) {
        mask->mTexture->UpdateEnd();
        TextureUtils::PostUpdateEnd(mask->mTexture, maskSwizzled);
        mask->DelRef();
    }
    source->mTexture->UpdateEnd();
    TextureUtils::PostUpdateEnd(source->mTexture, swizzled);
    source->DelRef();
}
