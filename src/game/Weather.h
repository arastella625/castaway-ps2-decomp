#ifndef GAME_WEATHER_H
#define GAME_WEATHER_H

#include "common/eastl.h"
#include "common/types.h"
#include "common/Vector.h"

namespace Weather {
enum eDamageType { DAMAGE_TYPE_COUNT = 3 };
// Wii: Weather::DamageEvent. One amount per damage type for the clothes, and one for the
// skin. Nothing else is known.
struct DamageEvent {
    s16 amounts[DAMAGE_TYPE_COUNT]; // 0x00
    s16 skinAmount;                 // 0x06
    // Wii: a constructor; a memset that cXPerson::ApplyDamage inlines.
    DamageEvent() { memset(amounts, 0, sizeof(*this)); }
};
// Wii: Weather::Armor. One value per damage type, the same shape as DamageEvent. Its
// constructor is a memset, which cXObject::ApplyDamage inlines.
struct Armor {
    s16 values[4];
    Armor() { memset(values, 0, sizeof(values)); }
};
// Wii: Weather::WindLevelRef and RainLevelRef, rows of the weather quickdata, one per wind
// or rain level, named by WeatherManager's ms_szWindLevelNames and ms_szRainLevelNames.
// Each holds the damage an hour of that level does, one per damage type
// (WeatherManager::GetDamageEvents). Field names ours.
struct WindLevelRef {
    int mSeconds;        // 0x00  between two calls of ChangeWind
    f32 mMinSpeed;       // 0x04
    f32 mMaxSpeed;       // 0x08
    f32 mSpeedChange;    // 0x0c  the most a call changes the speed by, up or down
    f32 mTurn;           // 0x10  the same for the direction
    VECTOR<f32> mDamage; // 0x14
    u32 mPlantAnimID;    // 0x18  LoadWindyPlants
};
struct RainLevelRef {
    VECTOR<f32> mDamage; // 0x00
    u32 mAnimID;         // 0x04  the rain's animation
};
// Wii: Weather::FogLevelRef. Field names ours.
struct FogLevelRef {
    f32 mIntensity;      // 0x00
    VECTOR<f32> mColor;  // 0x04  red, green, blue
};
// Wii: Weather::WeatherSounds, a row of sounds with one name. Field name ours.
struct WeatherSounds {
    VECTOR<u32> mSounds; // 0x00
};
}  // namespace Weather

#endif
