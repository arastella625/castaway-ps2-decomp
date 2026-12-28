#include "game/cas/SimImageMaker.h"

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
