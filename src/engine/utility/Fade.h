#ifndef ENGINE_UTILITY_FADE_H
#define ENGINE_UTILITY_FADE_H

#include "common/types.h"

class EVec3;

// Wii: PyramidFade and HeightFade (engine/utility), what fades walls and floors out of the
// camera's way. The file name is ours.

// PS2 inlines SetInterestFade.
class PyramidFade {
public:
    u8 pad_0x0[0xc0];
    int mInterestFade;  // 0xc0
    u8 pad_0xc4[0x20];
    bool mEnabled;      // 0xe4

    void SetInterestFade(int type) { mInterestFade = type; }
    void SetEnabled(bool enabled);
    void DeriveDepthData();
    f32 CalcAlpha(const class EBound3 &box); // 0x45B5D8  Wii: TrapezoidFade's
};

// Wii: _interestFade, a TrapezoidFade.
extern PyramidFade g_interestFade; // 0x5A8790
extern PyramidFade g_pyramidFade; // 0x5A8898, from the store to 0x5A8958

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
};

extern HeightFade g_heightFade; // 0x5A89A0

#endif
