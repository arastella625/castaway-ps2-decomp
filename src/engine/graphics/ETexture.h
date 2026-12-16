#ifndef ENGINE_GRAPHICS_ETEXTURE_H
#define ENGINE_GRAPHICS_ETEXTURE_H

#include "common/types.h"

// Wii: ETexture (engine/graphics), a texture on the graphics device. Only the debug hook and
// three fields are declared; the vtable (Wii __vt__8ETexture) is not placed yet.
class ETexture {
public:
    u8 pad_0x0[0x10];
    u16 mWidth;       // 0x10  SkinCompositor::Reset compares both with the size it needs
    u16 mHeight;      // 0x12
    u8 pad_0x14[0x5];
    u8 field_0x19;    // 0x19  not 0 for an 8-bit texture with a palette (SkinCompositor)

    void Test1(int a, int b, int c, int d); // 0x402B68
};

#endif
