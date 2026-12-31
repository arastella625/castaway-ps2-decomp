#ifndef ENGINE_GRAPHICS_ERENDERSURFACE_H
#define ENGINE_GRAPHICS_ERENDERSURFACE_H

#include "common/types.h"
#include "common/EVec3.h"
#include "common/TRect.h"

// Wii: ERenderSurfaceDef, what a surface is made from. Field names ours, from ERLevel's shadow
// texture (0x189680) and the uses of GetXSize and GetYSize.
class ERenderSurfaceDef {
public:
    u32 mXSize;     // 0x00
    u32 mYSize;     // 0x04
    int mFormat;    // 0x08
    EVec3 mColor;   // 0x0c
    int field_0x18; // 0x18
    int field_0x1c; // 0x1c

    ERenderSurfaceDef() // Wii: a function; inlined on PS2
    {
        mXSize = mYSize = 64;
        mFormat = 3;
        field_0x18 = 1;
        field_0x1c = 1;
        mColor = EVec3(0.0f);
    }
};

// Wii: ERenderSurface, something the graphics device renders into (EGraphics slot 27 makes
// one). The PS2 vptr sits at 0x20, after fields not placed yet; EWindow::SetRenderSurface
// (0x40B690) proves the offset and slot 2. Virtual order from the Wii vtable.
class ERenderSurface {
public:
    u8 mUnknown0[0x20]; // 0x00
    // vptr                0x20

    virtual ~ERenderSurface();
    virtual bool Create(const ERenderSurfaceDef &def); // EGraphics destroys it when this fails
    virtual void GetOutputRect(TRect<f32> &rect); // slot 2
    // Pure on the Wii too, so it gives no name. This one is ours.
    virtual void PureSlot4() = 0;
    virtual u32 GetXSize(); // +0x28  ERLevel::DrawShadowMask converts both from unsigned
    virtual u32 GetYSize(); // +0x30
};

#endif
