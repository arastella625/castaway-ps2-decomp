#ifndef GAME_LEVEL_LIGHTINGENTRY_H
#define GAME_LEVEL_LIGHTINGENTRY_H

#include "common/BitFlags.h"
#include "common/EVec3.h"
#include "common/Vector.h"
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
    f32 mTime;                  // 0x00  the hour it starts at
    EVec3 *mColor;              // 0x04
    f32 mIntensity;             // 0x08
    f32 mShade;                 // 0x0C  gloom takes it to 0.18
    EVec3 *mAmbientColor;       // 0x10
    f32 mAmbientIntensity;      // 0x14
    f32 mPointLightDimmer;      // 0x18  goes to ERLevel::mPointLightDimmer
    f32 mOutsidePitch;          // 0x1C
    f32 mOutsideYaw;            // 0x20
    EVec3 *mOutsideColor;       // 0x24
    f32 mOutsideIntensity;      // 0x28
    f32 mOtherPitch;            // 0x2C
    f32 mOtherYaw;              // 0x30
    EVec3 *mOtherColor;         // 0x34
    f32 mOtherIntensity;        // 0x38
    LightingSkyLight mSkyLight; // 0x3C
    // Bit 0: the sun is up; bits 1 and 2: the time counts from sunrise or sunset
    // (WeatherManager::UpdateSunMoon).
    BitFlags<u32> mFlags;       // 0x4C
};
STATIC_ASSERT(LightingEntry, sizeof(LightingEntry) == 0x50);

// Wii: Level::CreatedLightingEntry, a row with room for its own colours. Field names ours.
struct CreatedLightingEntry : public LightingEntry {
    EVec3 mOwnColor;         // 0x50
    EVec3 mOwnOutsideColor;  // 0x5C
    EVec3 mOwnAmbientColor;  // 0x68
    EVec3 mOwnSkyColor;      // 0x74
    EVec3 mOwnOtherSkyColor; // 0x80
    EVec3 mOwnOtherColor;    // 0x8C

    CreatedLightingEntry()
    {
        mColor = &mOwnColor;
        mOutsideColor = &mOwnOutsideColor;
        mOtherColor = &mOwnOtherColor;
        mAmbientColor = &mOwnAmbientColor;
        mSkyLight.mColor = &mOwnSkyColor;
        mSkyLight.mOtherColor = &mOwnOtherSkyColor;
        mFlags = 0;
    }
};

// Wii: Level::LightingSequence. Field names ours.
struct LightingSequence {
    VECTOR<LightingEntry> mEntries; // 0x00
    int mSunrise;                   // 0x04  the entry whose time is sunrise
    int mSunset;                    // 0x08

    // Wii: a function, inlined on PS2 (WeatherManager::UpdateSunMoon). The entries around a time.
    void GetIndices(f32 time, f32 sunrise, f32 sunset, int &last, int &next) const
    {
        int count = mEntries.size();
        int i;
        for (i = 0; i < count; i++) {
            f32 start = mEntries[i].mTime;
            if (mEntries[i].mFlags[1])
                start += sunrise;
            else if (mEntries[i].mFlags[2])
                start += sunset;
            if (start > time)
                break;
        }
        last = (i - 1 + count) % count;
        next = i % count;
    }
};

}

#endif
