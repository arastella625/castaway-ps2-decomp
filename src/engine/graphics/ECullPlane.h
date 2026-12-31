#ifndef ENGINE_GRAPHICS_ECULLPLANE_H
#define ENGINE_GRAPHICS_ECULLPLANE_H

#include "common/EBound3.h"
#include "common/EVec4.h"

// Wii: ECullPlane, a plane and, on each axis, which of a box's two corners lies furthest along the
// plane's normal and which least far. Each is a word's place in an EBound3.
struct ECullPlane {
    EVec4 mPlane; // 0x00
    u8 mFar[3];   // 0x10
    u8 mNear[3];  // 0x13

    void SetPlane(const EVec4 &plane); // 0x3F5640
    // Whether all of the box is on the plane's front side. Name ours; inlined on both builds.
    bool IsOutside(const EBound3 &box) const
    {
        const f32 *corners = &box.mMin.x;
        return corners[mFar[0]] * mPlane.x + corners[mFar[1]] * mPlane.y + corners[mFar[2]] * mPlane.z + mPlane.w >
               0.0f;
    }
} __attribute__((aligned(16))); // PyramidFade's five sit 0x20 apart, from 0x10

#endif
