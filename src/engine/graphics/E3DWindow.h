#ifndef ENGINE_GRAPHICS_E3DWINDOW_H
#define ENGINE_GRAPHICS_E3DWINDOW_H

#include "engine/graphics/EWindow.h"

struct EBound3;
struct EBoundSphere;

// Wii: E3DWindow, a window with a camera. PS2 vtable 0x501008, not laid out yet; only what
// the visibility tests call is declared.
class E3DWindow {
public:
    void TransformToWorld(const struct EVec2 &screen, struct EVec3 &world); // 0x3EC570
    void TransformToScreen(const struct EVec3 &world, struct EVec2 &screen); // 0x3EC348
    void SetViewport(const TRect<float> &rect); // 0x402E88
    int Test(const EBoundSphere &sphere); // 0x3EBB20
    int Test(const EBound3 &box);         // 0x3EBC80
};

#endif
