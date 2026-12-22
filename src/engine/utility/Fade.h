#ifndef ENGINE_UTILITY_FADE_H
#define ENGINE_UTILITY_FADE_H

#include "common/types.h"

// Wii: PyramidFade and HeightFade (engine/utility), what fades walls and floors out of the
// camera's way. The file name is ours.

// Only SetInterestFade (a store at +0xC0) is declared; PS2 inlines it.
class PyramidFade {
public:
    u8 pad_0x0[0xc0];
    int mInterestFade;  // 0xc0

    void SetInterestFade(int type) { mInterestFade = type; }
};

extern PyramidFade g_pyramidFade; // 0x5A8898, from the store to 0x5A8958

// The setter is a one-store inline on the Wii but a call on PS2
// (BlueprintInteractor::SetBlueprintModeInteractorChanging).
class HeightFade {
public:
    void SetCeilingForceInvisible(bool on); // 0x4641E0
};

extern HeightFade g_heightFade; // 0x5A89A0

#endif
