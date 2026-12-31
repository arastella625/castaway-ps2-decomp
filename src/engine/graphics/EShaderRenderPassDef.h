#ifndef ENGINE_GRAPHICS_ESHADERRENDERPASSDEF_H
#define ENGINE_GRAPHICS_ESHADERRENDERPASSDEF_H

#include "common/types.h"
#include "common/EVec2.h"

// Wii: EShaderRenderPassDef, one pass of a shader, 0x38 bytes (TArray<EShaderRenderPassDef>::
// SetSize 0x100FD0 steps by 0x38). ERShader::AddRefSubResources reads one for each texture: a
// texture is wanted where field_0x0 is set. field_0x4 of the first pass lists the extra textures
// in the same way. Field names are ours.
struct EShaderRenderPassDef {
    u32 field_0x0;   // 0x0  the pass's texture (EShader::SetTexture)
    void **field_0x4; // 0x4  the extra textures (EShader::SetMultiTexture)
    u8 *field_0x8;   // 0x8  frame table: which extra texture each frame shows (EShader::Update)
    s16 field_0xc;   // 0xC  8 by default
    // Bit 3 is the z test (EShader::ClearZTest), bit 6 scrolls the texture (EShader::Update).
    // Name ours.
    u8 mFlags;       // 0xE
    u8 field_0xf;    // 0xF  0x44 by default
    f32 mAlphaTestThreshold; // 0x10  EShader::SetAlphaTestThreshold
    f32 field_0x14;  // 0x14
    u8 field_0x18;   // 0x18  0x7F by default (0xFF on the Wii)
    u8 field_0x19;   // 0x19
    u8 field_0x1a;   // 0x1A
    u8 field_0x1b;   // 0x1B
    u8 field_0x1c;   // 0x1C  how many extra textures field_0x4 has (EShader::Validate)
    u8 mFrameTicks;  // 0x1D  updates each frame lasts
    u16 mFrameCount; // 0x1E  entries in the frame table
    EVec2 mScroll;   // 0x20  how far the texture moves in a second
    EVec2 field_0x28; // 0x28
    EVec2 field_0x30; // 0x30

    // field_0xf is the GS's ALPHA register: four selectors, where a 1 in a, b or d is the frame buffer (0x44
    // is the usual blend). Bit 0x40 of field_0xc turns blending on. Names ours.
    struct Blend {
        u8 a : 2;
        u8 b : 2;
        u8 c : 2;
        u8 d : 2;
    };
    bool BlendsWithScreen()
    {
        bool blends = false;
        if (field_0xc & 0x40) {
            Blend blend = *(Blend *)&field_0xf;
            if (blend.a == 1 || blend.b == 1 || blend.d == 1)
                blends = true;
        }
        return blends;
    }

    // Wii keeps this one as a function; PS2 inlines both.
    void MakeDefault()
    {
        field_0x0 = 0;
        field_0x4 = 0;
        field_0x8 = 0;
        field_0xc = 8;
        mFlags = 0x18;
        field_0xf = 0x44;
        field_0x18 = 0x7F;
        field_0x19 = 0;
        field_0x1a = 0;
        field_0x1b = 0;
        field_0x1c = 0;
        mFrameTicks = 0;
        mFrameCount = 0;
        mAlphaTestThreshold = 0.5f;
        field_0x14 = 0.0f;
        mScroll = EVec2(0.0f);
        field_0x28 = EVec2(0.0f);
        field_0x30 = EVec2(0.0f);
    }
    EShaderRenderPassDef()
    {
        MakeDefault();
        mFlags = 0x18;
    }
};

#endif
