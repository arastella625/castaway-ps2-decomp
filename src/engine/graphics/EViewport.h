#ifndef ENGINE_GRAPHICS_EVIEWPORT_H
#define ENGINE_GRAPHICS_EVIEWPORT_H

#include "common/EVec4.h"

// Wii: EViewport, how clip space maps onto the screen. E3DWindow::TransformToScreen multiplies
// by the first and adds the second.
class EViewport {
public:
    EVec4 mScale;  // 0x00
    EVec4 mOffset; // 0x10
};

#endif
