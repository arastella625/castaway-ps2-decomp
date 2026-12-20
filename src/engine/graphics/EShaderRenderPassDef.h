#ifndef ENGINE_GRAPHICS_ESHADERRENDERPASSDEF_H
#define ENGINE_GRAPHICS_ESHADERRENDERPASSDEF_H

#include "common/types.h"

// Wii: EShaderRenderPassDef, one pass of a shader, 0x38 bytes (TArray<EShaderRenderPassDef>::
// SetSize 0x100FD0 steps by 0x38). ERShader::AddRefSubResources reads one for each texture: a
// texture is wanted where field_0x0 is set. field_0x4 of the first pass lists the extra textures
// in the same way. Field names are ours.
struct EShaderRenderPassDef {
    u32 field_0x0;   // 0x0  the pass's texture (EShader::SetTexture)
    void **field_0x4; // 0x4  the extra textures (EShader::SetMultiTexture)
    void *field_0x8; // 0x8  frame table (Wii EShader::Update)
    u8 pad_0xc[0x2];
    u8 mFlags;       // 0xE  bit 3 is the z test (EShader::ClearZTest). Name ours.
    u8 pad_0xf[0x1];
    f32 mAlphaTestThreshold; // 0x10  EShader::SetAlphaTestThreshold
    u8 pad_0x14[0x8];
    u8 field_0x1c;   // 0x1C  set in the first entry when field_0x4 holds extra textures (GetTexture)
    u8 pad_0x1d[0x1b];
};

#endif
