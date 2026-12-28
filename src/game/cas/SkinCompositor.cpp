#include "game/cas/SkinCompositor.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ETexture.h"
#include "engine/graphics/ETextureDef.h"
#include "engine/resource/ERTexture.h"
#include "engine/utility/TextureUtils.h"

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

// Wii's name: the whole quadrant at Create-a-Sim's size.
void SkinCompositor::CreateSkinQuadrantHiRes(ERTexture *target, u8 location, CasSimDescription &description)
{
    CreateSkin(target, location, description, false);
}
