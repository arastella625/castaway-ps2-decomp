#ifndef ENGINE_GRAPHICS_ECULLPLANE_H
#define ENGINE_GRAPHICS_ECULLPLANE_H

#include "common/EVec4.h"

// Wii: ECullPlane, a plane and, on each axis, which of a box's two corners lies furthest along the
// plane's normal and which least far. Each is a word's place in an EBound3.
struct ECullPlane {
    EVec4 mPlane; // 0x00
    u8 mFar[3];   // 0x10
    u8 mNear[3];  // 0x13

    void SetPlane(const EVec4 &plane); // 0x3F5640
};

#endif
