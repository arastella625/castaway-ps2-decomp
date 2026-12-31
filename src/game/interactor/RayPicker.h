#ifndef GAME_INTERACTOR_RAYPICKER_H
#define GAME_INTERACTOR_RAYPICKER_H

#include "common/types.h"
#include "common/EBound3.h"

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

    // Wii's name, inlined on PS2 (RayPickerBox.h): where a ray leaves a box, if it goes through it.
    static bool IntersectRayAABB(EVec3 from, const EVec3 &dir, const EBound3 &box, f32 &distance, EVec3 &hit);
};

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
