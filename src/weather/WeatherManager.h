#ifndef WEATHER_WEATHERMANAGER_H
#define WEATHER_WEATHERMANAGER_H

#include "common/types.h"
#include "common/BitFlags.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"

// Wii: WeatherManager (weather/unity), the one instance at Globs::pWeatherManager. Only what
// the decompiled functions use is declared.
class WeatherManager {
public:
    u32 pad_0x0[0x13];
    BitFlags<u32> mFlags; // 0x4c  bit 7 keeps the rain on
    u32 pad_0x50[0x1e];
    int mCloudLevel; // 0xc8
    u32 pad_0xcc[0xe9];
    int mMoonPhase; // 0x470  Wii +0x46C

    // Wii keeps it as a function in simulator/core; PS2 inlines it (MODTarget::GetIsCloudy).
    int GetCloudLevel() const { return mCloudLevel; }
    // Wii keeps it as a function in tsc6; PS2 inlines it (MODTarget::UpdateMood).
    int GetMoonPhase() const { return mMoonPhase; }
    // Wii's name; CreateASimBaseState::Reset calls it at the same place.
    void Suspend(); // 0x353140
    void Resume(GameTime time); // 0x353288
    void SetToDefaultWeather(); // 0x3566A0
    // Wii: a function in game/cas, inlined on PS2 (CasSceneInGame::DoFirstUpdate).
    void SetForceRain(bool force) { mFlags.setFlag(7, force); }
};

// Wii: GetWeatherManager__Fv (game/animation), inlined on PS2.
inline WeatherManager *GetWeatherManager()
{
    return Globs::pWeatherManager;
}

#endif
