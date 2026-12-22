#ifndef ENGINE_GRAPHICS_EMIRRORPORTAL_H
#define ENGINE_GRAPHICS_EMIRRORPORTAL_H

#include "common/types.h"
#include "common/EVec3.h"

class EResource;

// Wii: EMirrorPortal, a mirror's view of the scene. Only what the Create-a-Sim scenes use is
// declared.
class EMirrorPortal {
public:
    f32 mFieldOfView; // 0x00
    EVec3 mCorners[4]; // 0x04  Wii: SetCorner writes 0xC-byte entries from +4. Name ours.
    void *mVertices;  // 0x34  0x140 bytes, four of something; StartRendering draws them
    int mNumCorners;  // 0x38
    EMat4 *field_0x3c; // 0x3c
    EMat4 *field_0x40; // 0x40
    EResource *mMirrorShader; // 0x44
    f32 mNearPlane;   // 0x48
    f32 mFarPlane;    // 0x4c
    bool mRendering;  // 0x50  StartRendering sets it

    EMirrorPortal();  // 0x3F6690
    ~EMirrorPortal(); // 0x406470

    void SetMirrorShader(u32 shader);                // 0x406548
    void SetNumCorners(int count);                   // 0x406510
    void SetCorner(int index, const EVec3 &corner);  // 0x406518

    // Wii: a function, inlined on PS2 (CasSceneDefault::SetMirrorProjectionParams).
    void SetProjectionParams(f32 fieldOfView, f32 nearPlane, f32 farPlane)
    {
        mFieldOfView = fieldOfView;
        mNearPlane = nearPlane;
        mFarPlane = farPlane;
    }
};

#endif
