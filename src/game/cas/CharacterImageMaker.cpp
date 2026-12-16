#include "game/cas/SimImageMaker.h"

#include "engine/manager/ETextureManager.h"
#include "engine/resource/ERTexture.h"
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
