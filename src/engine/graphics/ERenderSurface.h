#ifndef ENGINE_GRAPHICS_ERENDERSURFACE_H
#define ENGINE_GRAPHICS_ERENDERSURFACE_H

#include "common/types.h"
#include "common/TRect.h"
#include "common/EVec3.h"

class ETexture;

// Wii: ERenderSurfaceDef, what EGraphics::CreateRenderSurface makes one from. Laid out from
// RayPicker::InitWindow, which has the Wii's constructor inlined. Field names ours.
class ERenderSurfaceDef {
public:
    int mWidth;        // 0x00  0x40 by default
    int mHeight;       // 0x04  0x40 by default
    int field_0x8;     // 0x08  3
    EVec3 mClearColor; // 0x0c  0
    int field_0x18;    // 0x18  1; RayPicker clears it for a 16-bit picture
    int field_0x1c;    // 0x1c  1; RayPicker clears it

    ERenderSurfaceDef()
    {
        mHeight = 0x40;
        mWidth = 0x40;
        field_0x8 = 3;
        field_0x18 = 1;
        field_0x1c = 1;
        mClearColor = EVec3(0.0f);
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
    // The rest of the Wii's order. It gives no name for the pure ones: theirs are ours.
    virtual void PureSlot3() = 0;
    virtual int GetXSize();
    virtual int GetYSize();
    virtual void SetFlags(u32 flags);
    virtual u32 GetFlags();
    virtual void PureSlot8() = 0;
    virtual bool CopyToTexture(ETexture *texture) = 0; // slot 9  RayPicker::CreateImageMultiSampled
    virtual void PureSlot10() = 0;
};

#endif
