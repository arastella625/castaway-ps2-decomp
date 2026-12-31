#ifndef GAME_LEVEL_LIGHTINGENTRY_H
#define GAME_LEVEL_LIGHTINGENTRY_H

#include "common/EVec3.h"
#include "common/BitFlags.h"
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
    // Bit 1: ERLevel's first offset is added to the time, bit 2: the second.
    BitFlags<u32> mFlags;       // 0x4C
};
STATIC_ASSERT(LightingEntry, sizeof(LightingEntry) == 0x50);

// Wii's name. The rows of a day in the order of their times.
struct LightingSequence {
    VECTOR<LightingEntry> mEntries;

    // Wii's name: the row the time is in, and the one after it.
    void GetIndices(f32 time, f32 firstOffset, f32 secondOffset, int &current, int &next) const
    {
        int count = mEntries.size();
        int last = count - 1;
        int i;
        for (i = 0; i < count; i++) {
            f32 start = mEntries[i].mTime;
            if (mEntries[i].mFlags[1])
                start += firstOffset;
            else if (mEntries[i].mFlags[2])
                start += secondOffset;
            if (start > time)
                break;
        }
        current = (i + last) % count;
        next = i % count;
    }
};

}

#endif
