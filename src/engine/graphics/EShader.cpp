#include "engine/graphics/ERShader.h"

// Wii: EShader's own methods are in engine/graphics (unity.cpp); on PS2 they follow ERC's and
// come before ESubModel's.

// Wii: the extra textures' entry of the current pass when flag 0x4000000 is set, otherwise
// the given pass's texture.
ETexture *EShader::GetTexture(int pass) const
{
    if (mProperties & 0x4000000) {
        Buffers *buffers = mBuffers;
        if (buffers->field_0x1c && buffers->field_0x4)
            return (ETexture *)buffers->field_0x4[mCurrentPass];
    } else {
        Buffers *buffer = &mBuffers[pass];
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
    for (u32 i = 0; i < mTextureCount; i++) {
        Buffers *buffer = &mBuffers[i];
        buffer->mFlags &= ~8;
    }
}
