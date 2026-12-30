#ifndef ENGINE_GRAPHICS_EMIRRORPORTAL_H
#define ENGINE_GRAPHICS_EMIRRORPORTAL_H

#include "common/types.h"

// Wii: EMirrorPortal, a mirror's view of the scene. Only what the Create-a-Sim scenes use is
// declared.
class EMirrorPortal {
public:
    f32 mFieldOfView; // 0x00
    u8 pad_0x4[0x44];
    f32 mNearPlane;   // 0x48
    f32 mFarPlane;    // 0x4c

    ~EMirrorPortal(); // 0x406470

    // Wii: a function, inlined on PS2 (CasSceneDefault::SetMirrorProjectionParams).
    void SetProjectionParams(f32 fieldOfView, f32 nearPlane, f32 farPlane)
    {
        mFieldOfView = fieldOfView;
        mNearPlane = nearPlane;
        mFarPlane = farPlane;
    }
};

#endif
