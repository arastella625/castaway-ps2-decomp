#include "engine/graphics/ERShader.h"
#include "engine/graphics/EGraphics.h"

// Wii: EShader's own methods are in engine/graphics (unity.cpp); on PS2 they follow ERC's and
// come before ESubModel's.

// Wii: EShaderDef's constructor (inlined) builds the default definition: one pass, a white
// material. The magic word marks a live shader; the destructor overwrites it.
EShader::EShader()
{
    field_0x44 = 0;
    mMagic = 0x900DBEEF;
    mCurrentPass = 0;
    mFrame = 0;
    mFrameTimer = 0;
}

EShader::~EShader()
{
    RemoveFromUpdateList();
    mMagic = 0xDEADBEEF;
}

// Wii: copies the definition; a shader with bit 31 or bit 26 of its properties animates, so it
// goes on the update list.
bool EShader::Create(EShaderDef &def)
{
    mDef = def;
    if ((mDef.mProperties & 0x80000000) || (mDef.mProperties & 0x4000000))
        AddToUpdateList();
    return true;
}

// Wii: a new shader from the same definition, at the same point of its animation.
EShader *EShader::Clone()
{
    EShader *shader = _pGfx->CreateShader(mDef);
    if (!shader)
        return 0;
    shader->mMagic = mMagic;
    shader->mCurrentPass = mCurrentPass;
    shader->mFrame = mFrame;
    shader->mFrameTimer = mFrameTimer;
    return shader;
}

// The base class's small virtuals (Wii bodies). PS2 emitted them after E3DWindow's code.
void EShader::Select(ERC *erc, u32 a)
{
}

void EShader::SetSurfaceProperty(u32 property)
{
    mDef.mProperties |= property;
}

void EShader::SetSortOffset(s16 offset)
{
    mDef.mSortOffset = offset;
}

void EShader::ClearSurfaceProperty(u32 property)
{
    mDef.mProperties &= ~property;
}

void EShader::SetTexture(ETexture *texture, int pass)
{
    mDef.mPasses[pass].field_0x0 = (u32)texture;
}

void EShader::SetMultiTexture(ETexture *texture, int index)
{
    mDef.mPasses.mData->field_0x4[index] = texture;
}

void EShader::SetAlternateShader(EShader *shader)
{
}

void EShader::SetAlphaTestThreshold(f32 threshold, int pass)
{
    mDef.mPasses[pass].mAlphaTestThreshold = threshold;
}

void EShader::UpdateMaterialCoefficients()
{
}

// Wii: the extra textures' entry of the current pass when flag 0x4000000 is set, otherwise
// the given pass's texture.
ETexture *EShader::GetTexture(int pass) const
{
    if (mDef.mProperties & 0x4000000) {
        EShaderRenderPassDef *buffers = mDef.mPasses.mData;
        if (buffers->field_0x1c && buffers->field_0x4)
            return (ETexture *)buffers->field_0x4[mCurrentPass];
    } else {
        EShaderRenderPassDef *buffer = &mDef.mPasses.mData[pass];
        return (ETexture *)buffer->field_0x0;
    }
    return 0;
}

// Wii: the base class sends the ordinary state with no flags.
void EShader::SelectForShadowMask(ERC *erc)
{
    Select(erc, 0);
}

// Wii: clears bit 3 of every pass's flags at +0xE.
void EShader::ClearZTest()
{
    for (u32 i = 0; i < mDef.mTextureCount; i++) {
        EShaderRenderPassDef *buffer = &mDef.mPasses.mData[i];
        buffer->mFlags &= ~8;
    }
}
