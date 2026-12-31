#include "game/cas/SimImageMaker.h"

#include "base/core/engine/dependencies/ERTQuantize.h"
#include "common/EGlobal.h"
#include "common/EVec2.h"
#include "common/EVec4.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "engine/graphics/ERenderSurface.h"
#include "engine/manager/ETextureManager.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ETexture.h"
#include "engine/resource/ERTexture.h"
#include "engine/utility/TextureUtils.h"
#include "game/cas/ReleaseMacros.h"
#include "game/cas/SimRenderer.h"

CharacterImageMaker::~CharacterImageMaker()
{
}

void CharacterImageMaker::OverrideImageSize(u32 width, u32 height, u32 depth)
{
    mWidth = width;
    mHeight = height;
    mDepth = depth;
}

void CharacterImageMaker::OverrideBackground(u32 background)
{
    RELEASE_RESOURCE(mBackground);
    if (background)
        mBackground = (ERTexture *)_textureman.AddRef(background, 0, 0);
}

void CharacterImageMaker::RenderCharacter(ERC *erc)
{
    const EMat4 *matrices = mAnimController.mNodeMatrices;
    u32 count = mAnimController.GetNodeCount();
    SimRenderer::Render(erc, mModel, mAnimController, mShader, matrices, count, true, true, true);
}

extern EVec3 kImagePosDefault;    // 0x50AAB0  the Wii has one of its own per file; names ours
extern EVec3 kImageRotDefault;    // 0x50AAC0
extern EVec3 kImageScaleDefault;  // 0x50AAD0

// One component at a time, as the Wii's EVec3 copy constructor does.
static inline void CopyVector(EVec3 &to, const EVec3 &from)
{
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}

CharacterImageMaker::CharacterImageMaker()
    : mWidth(0x20), mHeight(0x20), mDepth(8), field_0xc(0), field_0x10(0), mSpecies(Character::SPECIES_1), mShader(0)
{
    CopyVector(field_0x1c4, kImagePosDefault);
    CopyVector(field_0x1d0, kImageRotDefault);
    CopyVector(field_0x1dc, kImageScaleDefault);
    field_0x1e8 = 14.0f;
    mAnimID = SimImageMaker::kDefaultAnimID[0];
    mBackground = 0;
    mModel = 0;
}

// TextureUtils::ColorToArray32 with a local for each channel, which is how the two loops that then
// test for pink have it; with either form in all of them the registers differ.
static inline void UnpackDrawnColor(u32 color, u8 *array)
{
    u32 red = color & 0xff;
    u32 green = (color & 0xff00) >> 8;
    u32 blue = (color & 0xff0000) >> 16;
    u32 alpha = (color & 0xff000000) >> 24;
    array[0] = red;
    array[1] = green;
    array[2] = blue;
    array[3] = alpha;
}

// 5 bits a channel and one of alpha. Wii: TextureUtils::ArrayToColor16.
static inline void ArrayToColor16(const u8 *array, u16 *color)
{
    *color = array[2] << 10 | array[1] << 5 | array[0] | array[3] << 15;
}

// The pink that stands for no picture, bright or dark. Names ours.
static inline bool IsClearPink(const u8 *color)
{
    bool pink = false;
    if (color[0] >= 0xfd && color[1] <= 2 && color[2] >= 0xfd)
        pink = true;
    return pink;
}

static inline bool IsHalfClearPink(const u8 *color)
{
    bool pink = false;
    if (color[0] >= 0x80 && color[1] <= 0x7f && color[2] >= 0x80 && color[3] < 0x80)
        pink = true;
    return pink;
}

// Copies the drawn picture into a texture of the final depth, with the background, the
// catalogue's colour or nothing where the picture is pink. An 8-bit picture gets a palette of
// its own, whose last entry is the clear one.
ETexture *CharacterImageMaker::CopyToFinalImage(ETexture *image, bool catalog)
{
    int backgroundBits = 0;
    if (mBackground && (mBackground->mTexture->mDef.mWidth != mWidth || mBackground->mTexture->mDef.mHeight != mHeight))
        RELEASE_RESOURCE(mBackground);
    ETextureDef def;
    def.mWidth = mWidth;
    def.mHeight = mHeight;
    def.mBitsPerPixel = mDepth;
    def.field_0x14 = 0x100;
    def.mName = "*SimImageMaker_final*";
    if (mDepth == 8) {
        def.field_0x18 = 0;
        def.mFlags = 0;
        def.field_0x19 = 2;
        def.field_0x1b = 0x20;
    } else {
        def.field_0x18 = 1;
        def.mFlags = 0;
        def.field_0x19 = 0;
        def.field_0x1b = 0;
    }
    ETexture *result = _pGfx->CreateTexture(def);
    if (!result)
        return 0;
    bool swizzled = false;
    image->UpdateBegin(1);
    result->UpdateBegin(2);
    if (mBackground) {
        backgroundBits = mBackground->mTexture->mDef.mBitsPerPixel;
        swizzled = TextureUtils::PrepareTextureForUpdateBegin(mBackground->mTexture);
        mBackground->mTexture->UpdateBegin(1);
    }
    u32 count = mWidth * mHeight;
    void *background = 0;
    u32 *backgroundPalette = 0;
    int a;
    int b;
    if (mBackground) {
        background = mBackground->mTexture->UpdateMipLevel(0, a, b);
        if (backgroundBits == 8)
            backgroundPalette = (u32 *)mBackground->mTexture->UpdatePalette();
    }
    u8 pixel[4];
    u32 i;
    if (mDepth == 0x20) {
        u32 *from = (u32 *)image->UpdateMipLevel(0, a, b);
        u32 *to = (u32 *)result->UpdateMipLevel(0, a, b);
        for (i = 0; i < count; i++) {
            UnpackDrawnColor(from[i], pixel);
            bool clear = IsClearPink(pixel);
            bool halfClear = IsHalfClearPink(pixel);
            if (clear || halfClear) {
                if (background) {
                    switch (backgroundBits) {
                    case 8:
                        to[i] = backgroundPalette[((u8 *)background)[i]];
                        break;
                    case 0x20:
                        to[i] = ((u32 *)background)[i];
                        break;
                    default:
                        to[i] = 0;
                        break;
                    }
                } else if (catalog) {
                    TextureUtils::ArrayToColor32(kCatalogBackgroundColorArray, &to[i]);
                } else {
                    to[i] = 0;
                }
            } else {
                pixel[3] = TextureUtils::s_fullAlphaValue;
                TextureUtils::ArrayToColor32(pixel, &to[i]);
            }
        }
    } else if (mDepth == 0x10) {
        u16 *from = (u16 *)image->UpdateMipLevel(0, a, b);
        u16 *to = (u16 *)result->UpdateMipLevel(0, a, b);
        for (i = 0; i < count; i++) {
            pixel[0] = (from[i] & 0x1f) << 3;
            pixel[1] = (from[i] & 0x3e0) >> 2;
            pixel[2] = (from[i] & 0x7c00) >> 7;
            pixel[3] = TextureUtils::s_fullAlphaValue;
            if (pixel[0] >= 0xf8 && pixel[1] <= 8 && pixel[2] >= 0xf8) {
                if (background) {
                    u16 color;
                    switch (backgroundBits) {
                    case 8:
                        TextureUtils::ColorToArray32(backgroundPalette[((u8 *)background)[i]], pixel);
                        ArrayToColor16(pixel, &color);
                        to[i] = color;
                        break;
                    case 0x20:
                        TextureUtils::ColorToArray32(((u32 *)background)[i], pixel);
                        ArrayToColor16(pixel, &color);
                        to[i] = color;
                        break;
                    default:
                        to[i] = 0;
                        break;
                    }
                } else {
                    to[i] = 0;
                }
            } else {
                to[i] = from[i];
            }
        }
    } else if (mDepth == 8) {
        ERTQuantize *quantize = new ERTQuantize();
        if (!quantize->Init(0xff, 0x7c00, 0, 0, true)) {
            if (mBackground) {
                mBackground->mTexture->UpdateEnd();
                TextureUtils::PostUpdateEnd(mBackground->mTexture, swizzled);
            }
            delete quantize;
            return 0;
        }
        u32 *from = (u32 *)image->UpdateMipLevel(0, a, b);
        u32 *palette = (u32 *)result->UpdatePalette();
        u8 *to = (u8 *)result->UpdateMipLevel(0, a, b);
        for (i = 0; i < count; i++) {
            TextureUtils::ColorToArray32(from[i], pixel);
            quantize->AddPixel(pixel);
        }
        quantize->Compute();
        // The palette's size, and below the column: with a variable for each the game's copy of the
        // size into clearIndex goes away.
        u32 n = quantize->GetFullPaletteSize();
        for (i = 0; i < n; i++) {
            quantize->GetPaletteEntry(i, pixel);
            pixel[3] = TextureUtils::s_fullAlphaValue;
            TextureUtils::ArrayToColor32(pixel, &palette[i]);
        }
        u32 clearIndex = n;
        palette[clearIndex] = 0;
        for (u32 y = 0; y < mHeight; y++) {
            for (n = 0; n < mWidth; n++) {
                u32 index = y * mWidth + n;
                UnpackDrawnColor(from[index], pixel);
                if (pixel[0] >= 0xfd && pixel[1] <= 2 && pixel[2] >= 0xfd)
                    to[index] = clearIndex;
                else
                    to[index] = quantize->GetClosestColor(pixel);
            }
        }
        delete quantize;
    }
    image->UpdateEnd();
    result->UpdateEnd();
    if (mBackground) {
        mBackground->mTexture->UpdateEnd();
        TextureUtils::PostUpdateEnd(mBackground->mTexture, swizzled);
    }
    return result;
}

// Draws the picture at 64 by 64 and halves it.
ETexture *CharacterImageMaker::CreateImage32x32(bool a)
{
    u32 depth = mDepth;
    OverrideImageSizeInline(0x40, 0x40, 0x20);
    ETexture *image = CreateImage(a);
    if (!image)
        return 0;
    ETextureDef def(image->mDef);
    def.mHeight = 0x20;
    def.mWidth = 0x20;
    ETexture *half = _pGfx->CreateTexture(def);
    if (!half) {
        DESTROY_GFX(image);
        return 0;
    }
    u32 clear;
    TextureUtils::ArrayToColor32(kClearPinkArray, &clear);
    TextureUtils::CopyTexture32To32Half(image, half, 0x20, clear);
    DESTROY_GFX(image);
    OverrideImageSizeInline(0x20, 0x20, depth);
    ETexture *result = CopyToFinalImage(half, a);
    DESTROY_GFX(half);
    return result;
}

// The shadow map's surface serves when it is asked for and there is one.
void CharacterImageMaker::InitWindow(E3DWindow &window, ERC *erc)
{
    ERenderSurface *surface = 0;
    if (field_0x10)
        surface = _pGfx->GetShadowMapRenderSurface();
    if (!surface) {
        if (field_0x10)
            field_0x10 = 0;
        ERenderSurfaceDef def;
        def.mClearColor = EVec3(0.0f);
        def.mWidth = mWidth;
        def.mHeight = mHeight;
        def.field_0x18 = mDepth != 0x10;
        def.field_0x1c = 0;
        _pGfx->Flush();
        _pGfx->DiscardAllVram();
        surface = _pGfx->CreateRenderSurface(def);
    }
    window.SetProjection(field_0x1e8, 1.0f, 0.05f, 5.0f);
    window.SetRenderSurface(surface, 5);
    window.SetLookAt(field_0x1c4, field_0x1d0, field_0x1dc);
    window.Select(erc);
}

extern EVec4 kDefaultBackgroundColor; // 0x50AA30

// Draws the character on the background colour and copies the picture into a texture.
ETexture *CharacterImageMaker::CreateImage(bool a)
{
    if (field_0x10) {
        mWidth = 0x80;
        mHeight = 0x80;
        mDepth = 0x20;
    }
    if (!field_0x10 && mWidth == 0x20 && mHeight == 0x20)
        return CreateImage32x32(a);
    ERC *erc = _pGfx->Open((RCMode)0);
    E3DWindow window;
    InitWindow(window, erc);
    _globals.mDefaultShader->Select(erc, 0);
    erc->Rect(EVec2(0, 0), EVec2(1, 1), EVec2(0, 1), EVec2(1, 0), kDefaultBackgroundColor, 0.0f);
    erc->Lights(&mLights);
    PoseCharacter(erc);
    RenderCharacter(erc);
    _pGfx->Flush();
    ETextureDef def;
    def.mName = "*SimImageMaker_temp*";
    def.mWidth = mWidth;
    def.mHeight = mHeight;
    def.mBitsPerPixel = mDepth == 0x10 ? 0x10 : 0x20;
    def.field_0x18 = 1;
    def.field_0x19 = 0;
    def.field_0x14 = 0;
    ETexture *image = _pGfx->CreateTexture(def);
    ERenderSurface *surface = window.mSurface;
    surface->CopyToTexture(image);
    erc->RenderSurface(0, 5);
    window.SetRenderSurface(0, 5);
    window.Select(erc);
    if (!field_0x10)
        _pGfx->Destroy(surface);
    _pGfx->Close(erc);
    TextureUtils::VerticalFlip(image);
    if (field_0xc)
        TextureUtils::MakeTextureSepiaTone(image);
    ETexture *result = CopyToFinalImage(image, a);
    DESTROY_GFX(image);
    return result;
}
