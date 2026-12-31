#ifndef GAME_LEVEL_LIGHTINGENTRY_H
#define GAME_LEVEL_LIGHTINGENTRY_H

#include "common/EVec3.h"
#include "common/types.h"

namespace Level {

// Wii: Level::LightingSkyLight, the two lights that stand for the sky. The field names are ours.
struct LightingSkyLight {
    EVec3 *mColor;       // 0x0
    f32 mIntensity;      // 0x4
    EVec3 *mOtherColor;  // 0x8
    f32 mOtherIntensity; // 0xC
};

// Wii: Level::LightingEntry, one row of a lighting sequence. Only what the weather changes in it;
// the field names are ours. A lightning flash (ApplyWeatherEffects) takes light from the first
// light and the sky's second, gives it to the others, and turns the second light its own way.
struct LightingEntry {
    u8 pad_0x0[0x4];
    EVec3 *mColor;              // 0x04
    f32 mIntensity;             // 0x08
    f32 mShade;                 // 0x0C  gloom takes it to 0.18
    const EVec3 *mAmbientColor; // 0x10
    f32 mAmbientIntensity;      // 0x14
    u8 pad_0x18[0x4];
    f32 mOutsidePitch;          // 0x1C
    f32 mOutsideYaw;            // 0x20
    EVec3 *mOutsideColor;       // 0x24
    f32 mOutsideIntensity;      // 0x28
    u8 pad_0x2c[0x8];
    EVec3 *field_0x34;          // 0x34
    u8 pad_0x38[0x4];
    LightingSkyLight mSkyLight; // 0x3C
    int field_0x4c;             // 0x4C
};

// Wii: Level::CreatedLightingEntry, a row with room for its own colours. Field names ours.
struct CreatedLightingEntry : public LightingEntry {
    EVec3 mOwnColor;         // 0x50
    EVec3 mOwnOutsideColor;  // 0x5C
    EVec3 mOwnAmbientColor;  // 0x68
    EVec3 mOwnSkyColor;      // 0x74
    EVec3 mOwnOtherSkyColor; // 0x80
    EVec3 mOwnColor0x34;     // 0x8C

    CreatedLightingEntry()
    {
        mColor = &mOwnColor;
        mOutsideColor = &mOwnOutsideColor;
        field_0x34 = &mOwnColor0x34;
        mAmbientColor = &mOwnAmbientColor;
        mSkyLight.mColor = &mOwnSkyColor;
        mSkyLight.mOtherColor = &mOwnOtherSkyColor;
        field_0x4c = 0;
    }
};

}

#endif
