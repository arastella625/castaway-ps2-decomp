#ifndef GAME_INTERACTOR_RAYPICKER_H
#define GAME_INTERACTOR_RAYPICKER_H

#include "common/EBound3.h"
#include "common/EVec3.h"
#include "common/types.h"
#include "common/eastl.h"

class EInstance;

// Wii: RayPicker, which finds what is under the cursor: the screen's size, and the small
// window it draws the candidates into. Field names ours.
class RayPicker {
public:
    f32 mScreenWidth;   // 0x00  640
    f32 mScreenHeight;  // 0x04  448
    s16 field_0x8;      // 0x08  128
    s16 field_0xa;      // 0x0a  64
    s16 field_0xc;      // 0x0c  32
    u16 pad_0xe;        // 0x0e
    int field_0x10;     // 0x10
    int mMultisampling; // 0x14  Wii: SetMultisamplingOn
    int field_0x18;     // 0x18  5

    RayPicker();  // 0x17A5E0
    ~RayPicker(); // 0x17A628
    void SetMultisamplingOn(bool on) { mMultisampling = on; }
    // Wii's names. The nearest of the lot's standing walls under a point of the screen, and with
    // multisampling on, every one of them; and the nearest of a list by its box.
    EInstance *FindClosestArchitectureHit(class ESimsCam *camera, u32 x, u32 y, f32 &distance,
                                          eastl::vector<EInstance *, eastl::allocator> &hits,
                                          bool widen); // 0x162010
    EInstance *FindClosestBasedOnBBox(const eastl::vector<EInstance *, eastl::allocator> &instances,
                                      class ESimsCam *camera, u32 x, u32 y, f32 &distance,
                                      EVec3 &hit); // 0x1631A8
    // Wii's name; inlined on PS2 (SAnimator2::FindClosestWall).
    static bool IntersectRayAABB(EVec3 pos, const EVec3 &dir, const EBound3 &box, f32 &distance, EVec3 &hit);
};

// The library function: the game calls it, and a declaration under its own name would be
// taken for the compiler's builtin, which is one abs.s.
f32 CallFabsf(f32 x) __asm__("fabsf"); // 0x35D6E8

// Where the ray leaves the box, one pair of sides at a time.
inline bool RayPicker::IntersectRayAABB(EVec3 pos, const EVec3 &dir, const EBound3 &box, f32 &distance, EVec3 &hit)
{
    f32 enter = -3.4028235e38f;
    f32 leave = 3.4028235e38f;
    for (int i = 0; i < 3; i++) {
        if (CallFabsf(dir[i]) < 0.0001f) {
            if (pos[i] < box.mMin[i] || pos[i] > box.mMax[i])
                return false;
        } else {
            f32 a = (box.mMin[i] - pos[i]) / dir[i];
            f32 b = (box.mMax[i] - pos[i]) / dir[i];
            if (a > b) {
                f32 t = a;
                a = b;
                b = t;
            }
            if (a > enter)
                enter = a;
            if (b < leave)
                leave = b;
            if (leave < 0.0f || enter > leave)
                return false;
        }
    }
    distance = leave;
    hit = pos + dir * leave;
    return true;
}

// RayManipulator's constructor expands the first and its destructor skips the empty second,
// while RayInteractor's destructor, earlier in the game's one interactor source, calls it. So
// RayManipulator.cpp defines RAYPICKER_INLINE as inline, and RayPicker.cpp as nothing, to emit
// the out-of-line copies.
#ifdef RAYPICKER_INLINE

RAYPICKER_INLINE RayPicker::RayPicker()
    : mScreenWidth(640.0f),
      mScreenHeight(448.0f),
      field_0x8(128),
      field_0xa(64),
      field_0xc(32),
      field_0x10(0),
      mMultisampling(0),
      field_0x18(5)
{
}

RAYPICKER_INLINE RayPicker::~RayPicker()
{
}
#endif

#endif
