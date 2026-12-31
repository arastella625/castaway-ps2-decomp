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
    class EIStaticModel *mObject;    // 0x00  what the selected Sim uses: never faded. Name ours
    class EIStaticModel *mContainer; // 0x04  what holds that object. Name ours
    u8 pad_0x8[0x48];
    EVec4 field_0x50;    // 0x50  a plane; the signs of x and y choose the corners below
    u8 pad_0x60[0x50];
    f32 field_0xb0[2];   // 0xb0
    f32 field_0xb8[2];   // 0xb8  -field_0xc0 * field_0xb0
    f32 field_0xc0[2];   // 0xc0  1 or -1
    u8 pad_0xc8[0xc];
    EVec3 mSimPos;       // 0xd4  Wii: SetSimPos
    u8 field_0xe0[4];    // 0xe0  which float of an EBound3 to test
    bool mEnabled;       // 0xe4
    int mPointTest;      // 0xe8  Wii: SetPointTest
    f32 mExcludeFromFadeHeight; // 0xec  Wii: SetExcludeFromFadeHeight
    f32 mAlphaMin;       // 0xf0  Wii: SetAlphaMin
    int mInstantFade;    // 0xf4  Wii: SetInstantFade
    int mInterestFade;   // 0xf8  IsOutsideFadeVolume reads it
    u8 pad_0xfc[4];

    void SetInterestFade(int type) { mInterestFade = type; }
    // Wii's names, inlined on PS2 (SetupInterestFade).
    void SetInstantFade(bool instant) { mInstantFade = instant; }
    void SetExcludeFromFadeHeight(f32 height) { mExcludeFromFadeHeight = height; }
    void SetAlphaMin(f32 alpha) { mAlphaMin = alpha; }
    void SetPointTest(bool on) { mPointTest = on; }
    void SetSimPos(const EVec3 &pos) { mSimPos = pos; }
    f32 GetExcludeFromFadeHeight() const { return mExcludeFromFadeHeight; }
    f32 GetAlphaMin() const { return mAlphaMin; }
    int GetInstantFade() const { return mInstantFade; }
    // Wii's name. Two values are no instance: 0, and all bits set for one that is not on the lot.
    bool IsOutsideFadeVolume(class EInstance *instance, const EBound3 &box) const; // 0x45C020
    void Setup(const EVec3 &eye, const EVec3 *corners); // 0x45B8B8  Wii's name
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

    f32 mInterestX;   // 0x30  the point IsInterestPointInside2D tests. Names ours
    f32 mInterestY;   // 0x34
    u8 pad_0x38[8];

    // Wii's name, inlined on PS2 (ERLevel::Draw).
    bool IsInterestPointInside2D(const EBound3 &box) const
    {
        return box.mMax.x > mInterestX && box.mMin.x < mInterestX && box.mMax.y > mInterestY && box.mMin.y < mInterestY;
    }
    void SetEnabled(bool enabled);                    // 0x45C7E0  Wii's names
    void Setup(const EVec3 &start, const EVec3 &end); // 0x463FE8
    bool IsLineIntersected(const EBound3 &box) const; // 0x45C5E0
};

extern LineFade g_lineFade; // 0x5A8960

// Wii: TrapezoidFade, fades by the distance outside a set of planes.
class TrapezoidFade {
public:
    EVec3 mEye;        // 0x00  Wii: SetEye
    EVec3 mUp;         // 0x0c  Wii: SetUp
    EVec3 mInterest;   // 0x18  Wii: SetInterest
    EVec3 field_0x24;  // 0x24  what the planes are relative to
    u8 pad_0x30[0x18];
    f32 field_0x48;    // 0x48  SetParms' first three
    f32 field_0x4c;    // 0x4c
    f32 field_0x50;    // 0x50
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

    // Wii's names, inlined on PS2 (SetupInterestFade).
    void Enable(bool enabled) { mEnabled = enabled; }
    void SetEye(const EVec3 &eye)
    {
        mEye = eye;
        mDirty = true;
    }
    void SetUp(const EVec3 &up)
    {
        mUp = up;
        mDirty = true;
    }
    void SetInterest(const EVec3 &interest)
    {
        mInterest = interest;
        mDirty = true;
    }
    void SetParms(f32 a, f32 b, f32 c, f32 d, f32 e, f32 f, f32 g, f32 h, bool i, int numPlanes)
    {
        field_0x48 = a;
        field_0x4c = b;
        field_0x50 = c;
        field_0x54 = d;
        field_0x58 = e;
        field_0x5c = f;
        field_0x60 = g;
        field_0x64 = h;
        field_0x68 = i;
        mNumPlanes = numPlanes;
        mDirty = true;
    }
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
    EVec3 GenerateAdjustedInterestPt(const EVec3 &eye, EVec3 interest); // 0x45C950  Wii's name
    void SetCeilingForceInvisible(bool on); // 0x4641E0
    f32 GetWallAlpha(f32 alpha);            // 0x4641E8  Wii's name
};

extern HeightFade g_heightFade; // 0x5A89A0

#endif
