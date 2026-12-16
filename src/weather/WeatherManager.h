#ifndef WEATHER_WEATHERMANAGER_H
#define WEATHER_WEATHERMANAGER_H

#include "common/types.h"
#include "common/EVec3.h"
#include "game/simulator/core/Neighborhood.h"

// Wii: WeatherManager (weather/unity), the one instance at Globs::pWeatherManager. Only what
// the decompiled functions use is declared.
class WeatherManager {
public:
    u32 pad_0x0[0x32];
    int mCloudLevel; // 0xc8
    u32 pad_0xcc[0xe9];
    int mMoonPhase; // 0x470  Wii +0x46C
    u32 pad_0x474[0xc];
    EVec3 mSunMoonAdditionalOffset; // 0x4a4  SetSunMoonAdditionalOffset

    // Wii keeps it as a function in simulator/core; PS2 inlines it (MODTarget::GetIsCloudy).
    int GetCloudLevel() const { return mCloudLevel; }
    // Wii keeps it as a function in tsc6; PS2 inlines it (MODTarget::UpdateMood).
    int GetMoonPhase() const { return mMoonPhase; }
    // Wii's name; CreateASimBaseState::Reset calls it at the same place.
    void Suspend(); // 0x353140
    void Reset();   // 0x356578, Wii's name
    // Wii's names, by LotManager::PerformLotToLotTransition's calls in the Wii's order.
    void Resume(class GameTime time);               // 0x353288
    void AdvanceTime(class GameTime time);          // 0x353B28
    void SetWeatherState(const char *name, int a, bool b); // 0x352ED8
    // Wii keeps it as a function; PS2 inlines it (SequenceManager::SetupInitialSequenceStage).
    void SetSunMoonAdditionalOffset(const EVec3 &offset) { mSunMoonAdditionalOffset = offset; }
    void SetCurrentTime(const class GameTime &time); // 0x3566C8
};

// Wii: GetWeatherManager__Fv (game/animation), inlined on PS2.
inline WeatherManager *GetWeatherManager()
{
    return Globs::pWeatherManager;
}

#endif
