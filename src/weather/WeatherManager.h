#ifndef WEATHER_WEATHERMANAGER_H
#define WEATHER_WEATHERMANAGER_H

#include "common/types.h"
#include "common/BitFlags.h"
#include "game/simulator/core/Neighborhood.h"

// Wii: WeatherManager (weather/unity), the one instance at Globs::pWeatherManager. Only what
// the decompiled functions use is declared.
class WeatherManager {
public:
    u32 pad_0x0[0x13];
    BitFlags<u32> mFlags; // 0x4c
    u32 pad_0x50[2];
    s16 mCurrentHour;   // 0x58
    s16 mCurrentMinute; // 0x5a
    u32 pad_0x5c[0x1b];
    int mCloudLevel; // 0xc8
    u32 pad_0xcc[0xe9];
    int mMoonPhase; // 0x470  Wii +0x46C

    // Wii's names, inlined in MODTarget::GetTimeOfDayDisplayValue.
    bool IsSuspended() const { return mFlags[2]; }
    bool IsForceRain() const { return mFlags[7]; }
    // Wii keeps it as a function in simulator/core; PS2 inlines it (MODTarget::GetIsCloudy).
    int GetCloudLevel() const { return mCloudLevel; }
    // Wii keeps it as a function in tsc6; PS2 inlines it (MODTarget::UpdateMood).
    int GetMoonPhase() const { return mMoonPhase; }
    // Wii's name; CreateASimBaseState::Reset calls it at the same place.
    void Suspend(); // 0x353140
};

// Wii: GetWeatherManager__Fv (game/animation), inlined on PS2.
inline WeatherManager *GetWeatherManager()
{
    return Globs::pWeatherManager;
}

#endif
