#ifndef GAME_INTERACTOR_RAYMANIPULATOR_H
#define GAME_INTERACTOR_RAYMANIPULATOR_H

#pragma interface

#include "common/eastl.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/CursorMovementTracker.h"
#include "game/interactor/RayPicker.h"

class ISimInstance;
class EInstance;

namespace InteractorModule {

// Wii: RayManipulator, the base of the build-mode tools (object, wall and floor). It adds
// UpdateObjectGrabOffset to Interactor's vtable. PS2 vtable 0x4B1448. The fields are from the
// constructor, PS2 = Wii + 4 for most; the last word runs to 0x18c, FloorPainter's and
// ObjectManipulator's first known field.
class RayManipulator : public BlueprintInteractor {
public:
    EVec3 mFloorPos;        // 0x70  UpdateInteractorOnFloorPosition moves the cursor here
    EVec3 field_0x7c;       // 0x7c
    int field_0x88;         // 0x88  Wii byte; ResetCursor clears it
    int field_0x8c;         // 0x8c  Wii byte
    EVec3 field_0x90;       // 0x90
    RayPicker mPicker;      // 0x9c
    u32 pad_0xb8;           // 0xb8
    EVec3 mCameraRotationPoint; // 0xbc
    EVec3 field_0xc8;       // 0xc8
    u32 pad_0xd4;           // 0xd4
    eastl::vector<ISimInstance *, eastl::allocator> field_0xd8; // 0xd8
    eastl::vector<ISimInstance *, eastl::allocator> field_0xe8; // 0xe8
    int field_0xf8;         // 0xf8
    eastl::vector<EInstance *, eastl::allocator> field_0xfc;    // 0xfc
    eastl::vector<EInstance *, eastl::allocator> field_0x10c;   // 0x10c
    f32 field_0x11c;        // 0x11c  5
    // The names are RayInteractor's statics on the Wii, which its twins of these functions read.
    f32 mCameraSpeedScaleFactor; // 0x120  2
    f32 mScreenWidth;       // 0x124  640
    f32 mScreenHeight;      // 0x128  448
    s16 field_0x12c;        // 0x12c  128
    s16 field_0x12e;        // 0x12e  64
    u8 field_0x130;         // 0x130  32
    f32 field_0x134;        // 0x134  10
    f32 mLotScaleFactor;    // 0x138  0.1
    f32 mMinimumCameraTurnRadius; // 0x13c  6
    CursorMovementTracker mTracker; // 0x140
    EVec2 mArrowPos;        // 0x174  the cursor on the screen, in pixels
    EVec2 field_0x17c;      // 0x17c
    f32 field_0x184;        // 0x184
    int mScrollCamera;      // 0x188  Wii byte +0x1A0: command 0x14 is down. Name ours

    RayManipulator();           // 0x16E410

    virtual ~RayManipulator();  // 0x16E5D8
    virtual void Update(float seconds);
    virtual void GetInteractorInfo(InteractorInfo &info);
    virtual void UpdateObjectGrabOffset(const EVec3 &a);

    // Wii: m_blueprintMode or the byte at +0x1A0; PS2 reads only the flag.
    int AllowCursorNavigate() const;
    void Initialize();                  // 0x17BA58
    void ResetCursor();                 // 0x17BBC0
    void SetCameraRotationPoint(const EVec3 &point);   // 0x17BA38
    void ParseControls();               // 0x17BA78
    inline void ParseControlsInline();  // Update contains it
    void CastRay();                     // 0x16EA30  Wii's name
    void UpdateCameraPosition();        // 0x16F010  Wii's name
    EVec2 CalculateArrowPos(const EVec3 &pos);        // 0x170010
    void UpdateFloorOffset(f32 offset);               // 0x17BD60  Wii's name
    // Wii's name. Whether the ray from `from` along `direction` meets the instance's box, and where.
    int SimInstanceHitAABB(const EVec3 &direction, const EVec3 &from, ISimInstance *instance, EVec3 &hit,
                           f32 &distance); // 0x16F1F0
    void SetNewArrowPosition(const EVec2 &position);   // 0x17BB38
    void CalculateCameraRotationPoint(); // 0x17BC60
    f32 GetCameraSpeedScaledByZoom();   // 0x17BCF8
    int UpdateInteractorOnFloorPosition(); // 0x17BD40
    EVec2 GetArrowPos();                // 0x17BD70
    void RaySceneObjectsIntersectTest(EIObjectMan *man); // 0x16F630
    int IsCmdDown(u32 command) const;   // 0x17BDA8
    // Wii's name, inlined on PS2 (FloorPainter::Update).
    bool CurrentHitPointisValid() const { return mFloorPos.z >= 0.0f; }
    class EInstance *FindClosestWall(EVec3 &pos, bool now); // 0x16FBB8
    EVec3 GetWallCorner(EInstance *wall, const EVec3 &pos); // 0x16FE98  Wii's name
    void ClampPosToLot(EVec3 &pos, f32 *scale); // 0x16EDB0
    EVec3 GetPositionAlongCamZ(f32 distance);   // 0x16EEF0
};

}

#endif
