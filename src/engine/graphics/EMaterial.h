#ifndef ENGINE_GRAPHICS_EMATERIAL_H
#define ENGINE_GRAPHICS_EMATERIAL_H

#include "common/EVec4.h"

// Wii: EMaterial, two colours; EShaderDef holds one. Both start white: the Wii constructor sets
// the second to 1.0 and copies it into the first (__as__5EVec4Ff, then __as__5EVec4FRC5EVec4),
// which PS2 keeps as a copy through memory (EShader::EShader). PS2 aligns it to 16 bytes: EShaderDef
// leaves 0xC to 0x10 empty before it, and EShader::Create tests the properties with one `ld`,
// which GCC does only in a doubleword-aligned object. Field names ours.
class EMaterial {
public:
    EVec4 field_0x0;  // 0x00
    EVec4 field_0x10; // 0x10

    EMaterial() { field_0x0 = (field_0x10 = 1.0f); }
} __attribute__((aligned(16)));

#endif
