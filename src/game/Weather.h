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
    u32 pad_0x0[5];
    VECTOR<f32> mDamage; // 0x14
};
struct RainLevelRef {
    VECTOR<f32> mDamage; // 0x00
};
}  // namespace Weather

#endif
