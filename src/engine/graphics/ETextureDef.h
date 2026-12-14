#ifndef ENGINE_GRAPHICS_ETEXTUREDEF_H
#define ENGINE_GRAPHICS_ETEXTUREDEF_H

#include "common/types.h"

// Wii: ETextureDef, what EGraphics::CreateTexture builds a texture from. Laid out from the
// Wii constructor (__ct__11ETextureDefFv), which PS2 inlines (SkinCompositor::
// InitScratchpadTextures); the offsets are the same on both. Names are ours where the Wii
// shows only a value.
class ETextureDef {
public:
    u32 field_0x0;     // 0x00
    u32 field_0x4;     // 0x04
    u32 mFlags;        // 0x08  the Wii's InitScratchpadTextures sets 0x80; PS2 does not
    u32 field_0xc;     // 0x0c  not set by the constructor
    u16 mWidth;        // 0x10  0x40 by default
    u16 mHeight;       // 0x12  0x40 by default
    u16 field_0x14;    // 0x14
    u16 field_0x16;    // 0x16
    u8 field_0x18;     // 0x18  1
    u8 field_0x19;     // 0x19
    u8 mBitsPerPixel;  // 0x1a  0x20
    u8 field_0x1b;     // 0x1b
    const char *mName; // 0x1c

    ETextureDef()
    {
        field_0x0 = 0;
        field_0x4 = 0;
        mFlags = 0;
        mHeight = 0x40;
        mWidth = 0x40;
        field_0x18 = 1;
        field_0x19 = 0;
        mBitsPerPixel = 0x20;
        field_0x1b = 0;
        field_0x14 = 0;
        field_0x16 = 0;
        mName = 0;
    }
};

#endif
