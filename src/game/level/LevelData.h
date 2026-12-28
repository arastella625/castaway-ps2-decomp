#ifndef GAME_LEVEL_LEVELDATA_H
#define GAME_LEVEL_LEVELDATA_H

#include "common/types.h"
#include "common/BitFlags.h"
#include "common/Vector.h"

// Rows of the level quickdata (EGlobal +0x1AC). Wii's names for the types; the fields are
// only what the decompiled code reads.
namespace Level {
struct LightingSequence;

// Wii: Level::LevelData, one per house in WorldData's list.
struct LevelData {
    const LightingSequence *mLightingSequence; // 0x00
    // Bit 9: no wind or rain damage; bit 10: no earthquake damage
    // (WeatherManager::GetDamageEvents).
    BitFlags<u32> mFlags; // 0x04
    // Seconds from one try for an earthquake to the next (WeatherManager::SetWeatherState): a
    // day on every level but one, which has half. Name ours.
    int mQuakeCheckSeconds; // 0x08
    // Wii's WeatherManager::Update starts a quake when Effects::Rand2f is below it. Name ours.
    f32 mQuakeChance; // 0x0c
    // Scales the weather's damage, one per damage type (GetDamageEvents). Name ours.
    VECTOR<f32> mDamageScale; // 0x10
    u32 pad_0x14;
    // Both are added to the weather's fog (WeatherManager::SetFogLevel). Names ours.
    f32 mFogIntensity;     // 0x18
    VECTOR<f32> mFogColor; // 0x1c
};
STATIC_ASSERT(LevelData, sizeof(LevelData) == 0x20);

// Wii: Level::WorldData, the one row of table "WorldData".
struct WorldData {
    VECTOR<LevelData> mLevels; // 0x00  one per house, from house 1
    // An earthquake's damage, one per damage type: WeatherManager::GetDamageEvents and Wii's
    // TriggerEarthquakeEffect scale a random 0 to 1 by each. Name ours.
    VECTOR<f32> mQuakeDamage; // 0x04
    // Wii's TriggerEarthquakeEffect sets the next damage time this far on. Name ours.
    int mQuakeSeconds; // 0x08
    u32 pad_0xc[2];
    // The rain's model and skeleton (WeatherManager::SetRainLevel). Names ours.
    u32 mRainModelID;     // 0x14
    u32 mRainCharacterID; // 0x18
};
}

#endif
