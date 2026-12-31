#ifndef GAME_LEVEL_LEVELLIGHTINGTUNING_H
#define GAME_LEVEL_LEVELLIGHTINGTUNING_H

#include "common/types.h"

// Wii: LevelLightingTuning, the values a designer can put in place of the game's. Only what
// InterpolateToGraySky and ELightGrid::Update read.
class LevelLightingTuning {
public:
    f32 mFloorWallScale;            // 0x00  a floor corner by a wall is this much darker. Name ours
    u8 pad_0x4[0x5c];
    f32 mSkylightMaxGloomIntensity; // 0x60
    u8 pad_0x64[0x1c];
    f32 mOutsideMaxGloomIntensity;  // 0x80
    u8 pad_0x84[0x1c];
    f32 mPortalLuminaScale;         // 0xA0  ELightGrid::Update. Name ours
    u8 pad_0xa4[0x4];
    bool mOverride;                 // 0xA8  name ours

    // Wii: ProcessOverride<f>. Without an override, the value in use is written down.
    void ProcessOverride(f32 &value, f32 &tuned)
    {
        if (mOverride)
            value = tuned;
        else
            tuned = value;
    }
    void ProcessOutsideMaxGloomIntensity(f32 &value) { ProcessOverride(value, mOutsideMaxGloomIntensity); }
    void ProcessSkylightMaxGloomIntensity(f32 &value) { ProcessOverride(value, mSkylightMaxGloomIntensity); }
};

extern LevelLightingTuning g_levelLightingTuning; // 0x50BA30, our name

#endif
