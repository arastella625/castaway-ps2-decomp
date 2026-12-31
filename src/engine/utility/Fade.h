#ifndef ENGINE_UTILITY_FADE_H
#define ENGINE_UTILITY_FADE_H

#include "common/types.h"

#include "common/EBound3.h"
#include "common/EVec4.h"

// Wii: PyramidFade and HeightFade (engine/utility), what fades walls and floors out of the
// camera's way. The file name is ours.

// PS2 inlines SetInterestFade.
class PyramidFade {
public:
    u8 pad_0x0[0x50];
    EVec4 field_0x50;    // 0x50  a plane; the signs of x and y choose the corners below
    u8 pad_0x60[0x50];
    f32 field_0xb0[2];   // 0xb0
    f32 field_0xb8[2];   // 0xb8  -field_0xc0 * field_0xb0
    f32 field_0xc0[2];   // 0xc0  1 or -1
    u8 pad_0xc8[0x18];
    u8 field_0xe0[4];    // 0xe0  which float of an EBound3 to test
    bool mEnabled;       // 0xe4
    u8 pad_0xe8[0x10];
    int mInterestFade;   // 0xf8  IsOutsideFadeVolume reads it
    u8 pad_0xfc[4];

    void SetInterestFade(int type) { mInterestFade = type; }
    void SetEnabled(bool enabled);
    void DeriveDepthData();
};

extern PyramidFade g_pyramidFade; // 0x5A8860

// Wii: LineFade, hides what stands between two points.
class LineFade {
public:
    EVec3 mStart;     // 0x00
    EVec3 mEnd;       // 0x0c
    EVec3 mDirection; // 0x18
    EVec3 mInverse;   // 0x24  1 over each part of the direction
    EVec3 mTarget;    // 0x30  the end; without mBounded, x and y are out of reach
    int mBounded;     // 0x3c  Names ours

    void Setup(const EVec3 &start, const EVec3 &end); // 0x463FE8
    void SetBounded(int bounded);                     // 0x45C7E0, our name
    bool IsLineIntersected(const EBound3 &box) const; // 0x45C5E0
};

// Wii: TrapezoidFade, fades by the distance outside a set of planes.
class TrapezoidFade {
public:
    u8 pad_0x0[0x24];
    EVec3 field_0x24;  // 0x24  what the planes are relative to
    u8 pad_0x30[0x24];
    f32 field_0x54;    // 0x54
    f32 field_0x58;    // 0x58
    f32 field_0x5c;    // 0x5c
    f32 field_0x60;    // 0x60
    f32 field_0x64;    // 0x64
    bool field_0x68;   // 0x68  use the height too
    int mNumPlanes;    // 0x6c
    bool mEnabled;     // 0x70
    bool mDirty;       // 0x74
    u8 pad_0x78[8];
    EVec4 mPlanes[1];  // 0x80

    void Setup();                        // 0x45A538
    f32 CalcAlpha(const EBound3 &box);   // 0x45B5D8
};

extern TrapezoidFade g_interestFade; // 0x5A8790  Wii: _interestFade

// The setter is a one-store inline on the Wii but a call on PS2
// (BlueprintInteractor::SetBlueprintModeInteractorChanging).
class HeightFade {
public:
    f32 mHeight;                 // 0x0
    f32 mFade;                   // 0x4, 1 below 2.5, 0 from 3.0 up
    bool mCeilingForceInvisible; // 0x8

    void Setup(const EVec3& pos); // 0x464170
    void SetCeilingForceInvisible(bool on); // 0x4641E0
    f32 GetWallAlpha(f32 alpha);            // 0x4641E8  Wii's name
    // Wii's name. Between a point 3.5 from the camera and the target, by mFade.
    EVec3 GenerateAdjustedInterestPt(const EVec3 &eye, EVec3 target); // 0x45C950
};

extern HeightFade g_heightFade; // 0x5A89A0

#endif
