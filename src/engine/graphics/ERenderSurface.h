#ifndef ENGINE_GRAPHICS_ERENDERSURFACE_H
#define ENGINE_GRAPHICS_ERENDERSURFACE_H

#include "common/types.h"
#include "common/TRect.h"

class ERenderSurfaceDef;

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
