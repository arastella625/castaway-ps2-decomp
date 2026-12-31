#ifndef ENGINE_GRAPHICS_EMIRRORPORTAL_H
#define ENGINE_GRAPHICS_EMIRRORPORTAL_H

#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "common/EVec4.h"

class ERC;
class ERShader;
class E3DWindow;

// One corner of the mirror as StopRendering draws it: the 0x50 bytes ERC::TriStrip takes as an
// EGEVert. Name and field names ours, from BuildPortalGeometry.
struct EMirrorVertex {
    EVec4 mPosition;  // 0x00
    EVec4 field_0x10; // 0x10  0
    EVec2 mUV;        // 0x20
    u8 pad_0x28[8];   // 0x28
    int mColor[4];    // 0x30  0, 0, 0, 0xFF
    u8 pad_0x40[0x10];
};

// Wii: EMirrorPortal, a mirror's view of the scene. Only what the Create-a-Sim scenes use is
// declared.
class EMirrorPortal {
public:
    f32 mFieldOfView; // 0x00
    EVec3 mCorners[4]; // 0x04  Wii: SetCorner writes 0xC-byte entries from +4. Name ours.
    EMirrorVertex *mVertices; // 0x34  four of them
    int mNumCorners;  // 0x38
    EMat4 *field_0x3c; // 0x3c  the window's look-at matrix, while PushPortal has it changed
    EMat4 *field_0x40; // 0x40
    ERShader *mMirrorShader; // 0x44
    f32 mNearPlane;   // 0x48
    f32 mFarPlane;    // 0x4c
    bool mRendering;  // 0x50  StartRendering sets it

    EMirrorPortal();  // 0x3F6690
    ~EMirrorPortal(); // 0x406470

    void StartRendering(E3DWindow &window, ERC *erc); // 0x3F6780
    void StopRendering(E3DWindow &window, ERC *erc); // 0x3F6920
    void CalcMirrorMatrix();                         // 0x3F6A58  Wii's name
    void InitRC(ERC *erc);                           // 0x3F6DB8
    void BuildPortalGeometry();                      // 0x3F6EC0
    void PushPortal(E3DWindow &window);              // 0x4065A8
    void PopPortal(E3DWindow &window);               // 0x406640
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
