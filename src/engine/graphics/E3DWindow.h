#ifndef ENGINE_GRAPHICS_E3DWINDOW_H
#define ENGINE_GRAPHICS_E3DWINDOW_H

#pragma interface

#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec4.h"
#include "engine/graphics/EWindow.h"
#include "engine/graphics/EViewport.h"

struct EBound3;
struct EBoundSphere;
struct EVec2;

// Wii: E3DWindow, a window with a camera. PS2 vtable 0x501008. Every field sits 8 bytes below
// the Wii's, as in EWindow.
class E3DWindow : public EWindow {
public:
    EMat4 mLookAt;              // 0x0A0  world to camera
    EMat4 mCamera;              // 0x0E0  its inverse
    EMat4 mLookAtProjection;    // 0x120  CalcLookAtDotProjection
    EMat4 mProjection;          // 0x160
    EMat4 mInverseProjection;   // 0x1A0  ProjectionMatrixChanged: the projection, inverted
    EMat4 mUnitProjection;      // 0x1E0  the projection into 0..1 (SetOrthoProjection)
    TRect<f32> mViewportRect;   // 0x220  SetViewport, in the window's own coordinates
    TRect<f32> mOutputViewport; // 0x230  the same through the window matrix
    EViewport mWindowViewport;  // 0x240
    EViewport mViewport;        // 0x260  what Select passes to ERC::Viewport
    EVec3 mPosition;            // 0x280  the camera's
    f32 mFieldOfView;           // 0x28C  0 without perspective
    EVec3 mDirection;           // 0x290  the camera's
    f32 mAspect;                // 0x29C
    EVec4 mFrustum[5];          // 0x2A0  CalcViewportStructures: the near and the side planes
    f32 mNear;                  // 0x2F0
    f32 field_0x2f4;            // the near distance, at most 3.2
    f32 mFar;                   // 0x2F8
    // Which two corners of a box each plane tests: on each axis, a float's byte offset in EBound3.
    // CalcViewportStructures fills them.
    u8 mCornerA[5][3];          // 0x2FC
    u8 mCornerB[5][3];          // 0x30B
    u8 pad_0x31a[2];
    int mFrustumType;           // 0x31C  SetFrustumType; 1 from the constructor
    EVec3 mCorners[4];          // 0x320  the view's corner rays in camera space

    E3DWindow();                             // 0x3EA0E0
    // Wii: EWindow's, __nw__7EWindow; inlined on PS2 (CasScene allocates 0x350 bytes). The
    // matrices need 16-byte alignment.
    void *operator new(unsigned int size)
    {
        return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
    }
    // The game's destructor is the compiler's own: a class that holds an E3DWindow calls
    // EWindow's (0x40B620) straight away (~EPictureInPicture). Only E3DWindow.cpp declares it, to
    // write out the copy the vtable points at.
#ifdef E3DWINDOW_DEFINES_DESTRUCTOR
    virtual ~E3DWindow();                    // 0x402A38
#endif
    virtual void Select(ERC *rc);            // 0x402F90
    virtual void InputCoordinatesChanged();  // 0x403058
    virtual void OutputCoordinatesChanged(); // 0x403078
    virtual EWindow *Cast3DWindow();         // 0x402AB0

    void SetLookAt(const EMat4 &lookAt);              // 0x402DE8
    void SetLookAt(const EVec3 &eye, const EVec3 &at, const EVec3 &up); // 0x402E40
    void SetViewport(const TRect<f32> &rect);         // 0x402E88
    // Wii's names. The second also scales and stretches the result; the last two arguments' meaning
    // is open.
    // 0x3EA4C0
    void SetOrthoProjection(f32 left, f32 right, f32 bottom, f32 top, f32 nearPlane, f32 farPlane);
    void SetOrthoProjectionForUIHD(f32 left, f32 right, f32 bottom, f32 top, f32 nearPlane, f32 farPlane,
        f32 scaleX, f32 scaleY, f32 scaleZ, f32 stretchX, f32 stretchY); // 0x3EA220
    // Wii's name. The field of view in degrees, the aspect, and the near and far distances.
    void SetProjection(f32 fieldOfView, f32 aspect, f32 nearPlane, f32 farPlane); // 0x402D30
    // Wii's names. The form for the UI on a screen larger than the movie also takes the two ratios
    // of the sizes and three scales, which AptViewer::Draw leaves at 1.
    void SetOrthoProjection(f32 left, f32 right, f32 bottom, f32 top, f32 nearPlane, f32 farPlane); // 0x3EA4C0
    void SetOrthoProjectionForUIHD(f32 left, f32 right, f32 bottom, f32 top, f32 nearPlane, f32 farPlane,
                                   f32 ratioX, f32 ratioY, f32 a, f32 b, f32 c); // 0x3EA220
    void ProjectionMatrixChanged();                   // 0x402EE0
    void CalcLookAtDotProjection();                   // 0x402F58
    void SetFrustumType(int type);                    // 0x4030D0
    void CalcViewport();                              // 0x3EA648
    void CalcViewportRect();                          // 0x3EA6B8, our name
    void CalcViewportStructures();                    // 0x3EA738
    void LookAtMatrixChanged();                       // 0x3EC258
    // Wii's names. The direction from the camera through a point of the screen; 0 outside the view.
    int TransformToWorld(const EVec2 &screen, EVec3 &world);  // 0x3EC570
    int TransformToScreen(const EVec3 &world, EVec2 &screen); // 0x3EC348  0 behind the camera
    int TransformToScreen(const EVec3 &world, EVec3 &screen, f32 bias); // 0x3EC440  the depth too
    // Wii's name. Where a trapezoid of the screen lands on the height z: its top edge's height and
    // width, then its bottom edge's. Writes four corners.
    void Get3DQuadFromScreenTrapAtZ(f32 z, const f32 *trapezoid, EVec3 *quad); // 0x3EC9A0
    // Inlined on the Wii; name ours. Where the ray from the camera through `point` meets the height z.
    void GetGroundPoint(EVec3 &result, const EVec3 &point, f32 z); // 0x3EC798
    // Half the view's width and height at distance 1.
    void GetFOVLengths(f32 *width, f32 *height);      // 0x4030A0
    bool Test(const EBoundSphere &sphere);            // 0x3EBB20
    int Test(const EBound3 &box);                     // 0x3EBC80
    // Wii's name: x and y only.
    int TestAsRect(const EBound3 &box);               // 0x3EC050
};

#endif
