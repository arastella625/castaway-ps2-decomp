#ifndef ENGINE_GRAPHICS_ETEXTURE_H
#define ENGINE_GRAPHICS_ETEXTURE_H

#pragma interface

#include "engine/graphics/ETextureDef.h"

class EFile;

// Wii: ETexture (engine/graphics), a texture on the graphics device. PS2 vtable 0x500F70, the
// Wii's order; the platform's class fills the two pure slots.
class ETexture {
public:
    ETextureDef mDef; // 0x00  Create copies the whole of it
    u32 mMagic;       // 0x20  0x900DBEEF while it lives, 0xDEADBEEF after
    // vptr              0x24

    ETexture();                   // 0x40B518
    virtual ~ETexture();          // 0x40B578
    virtual void Select(int stage); // 0x402AB8
    virtual bool Lock();          // 0x402AD0
    virtual void Unlock();        // 0x402AD8
    virtual void Invalidate();    // 0x402AE0
    virtual void DisableMipmapping(); // 0x402AE8
    virtual bool UpdateBegin(int type) = 0; // Wii: ETextureUpdateType
    virtual void *UpdateMipLevel(int level, int &a, int &b); // 0x402AF0  where to write
    virtual void *UpdatePalette();                           // 0x402AF8
    virtual void *UpdatePaletteDeswizzled();                 // 0x402B00
    virtual void ClearTileFlags();   // 0x402B28
    virtual void ClearSwizzleFlag(); // 0x402B40
    virtual void SetSwizzleFlag();   // 0x402B58
    virtual void UpdateEnd() = 0;
    virtual bool Create(const ETextureDef &def);      // 0x40B5C0
    virtual void Test1(int a, int b, int c, int d);   // 0x402B68
    virtual void Validate();                          // 0x40B608

    void operator delete(void *block); // inline in ETexture.cpp
};
STATIC_ASSERT(ETexture_size, sizeof(ETexture) == 0x28);

#endif
