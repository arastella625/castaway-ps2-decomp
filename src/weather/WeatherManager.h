#ifndef WEATHER_WEATHERMANAGER_H
#define WEATHER_WEATHERMANAGER_H

#include "common/types.h"
#include "common/EVec3.h"
#include "common/ERQuickdata.h"
#include "common/Vector.h"
#include "game/simulator/core/Lot.h"
#include "common/BitFlags.h"
#include "game/simulator/core/Neighborhood.h"

// Wii: WeatherManager (weather/unity), the one instance at Globs::pWeatherManager. Only what
// the decompiled functions use is declared.
class WeatherManager {
public:
    // Wii: Weather::WeatherSequence, one step of a weather state.
    struct WeatherSequence {
        int mSeconds; // 0x00  how long it lasts. Name ours
    };
    // Wii: Weather::WeatherState, a quickdata row.
    struct WeatherState {
        VECTOR<WeatherSequence> mSequences; // 0x00  Name ours
    };

    ERQuickdata *mQuickdata;          // 0x00  the table the states are in
    u32 pad_0x4[0x12];
    BitFlags<u32> mFlags;             // 0x4c  AdvanceTime clears bit 0
    u32 pad_0x50[2];
    s16 mCurrentHour;                 // 0x58
    s16 mCurrentMinute;               // 0x5a
    u32 pad_0x5c[3];
    const WeatherState *mState;       // 0x68
    const WeatherSequence *mSequence; // 0x6c
    u32 pad_0x70;
    int mSequenceIndex;               // 0x74
    GameTime mSequenceStart;          // 0x78  when the step began. Names ours
    u32 pad_0x7c[0x13];
    int mCloudLevel; // 0xc8
    u32 pad_0xcc[0xe9];
    int mMoonPhase; // 0x470  Wii +0x46C
    u32 pad_0x474[0xc];
    EVec3 mSunMoonAdditionalOffset; // 0x4a4  SetSunMoonAdditionalOffset

    // Wii's names, inlined in MODTarget::GetTimeOfDayDisplayValue.
    bool IsSuspended() const { return mFlags[2]; }
    bool IsForceRain() const { return mFlags[7]; }
    // Wii keeps it as a function in simulator/core; PS2 inlines it (MODTarget::GetIsCloudy).
    int GetCloudLevel() const { return mCloudLevel; }
    // Wii keeps it as a function in tsc6; PS2 inlines it (MODTarget::UpdateMood).
    int GetMoonPhase() const { return mMoonPhase; }
    // Wii's name; CreateASimBaseState::Reset calls it at the same place.
    void Suspend(); // 0x353140
    void Reset();   // 0x356578, Wii's name
    // Wii's names, by LotManager::PerformLotToLotTransition's calls in the Wii's order.
    void Resume(class GameTime time);               // 0x353288
    int AdvanceTime(GameTime time);                 // 0x353B28
    void ChooseNewWeatherState();                   // 0x354468
    void SetWeatherState(const char *name, int a, bool b); // 0x352ED8
    // Wii keeps it as a function; PS2 inlines it (SequenceManager::SetupInitialSequenceStage).
    void SetSunMoonAdditionalOffset(const EVec3 &offset) { mSunMoonAdditionalOffset = offset; }
    void SetCurrentTime(const class GameTime &time); // 0x3566C8
    void SetToDefaultWeather(); // 0x3566A0
    // Wii: a function in game/cas, inlined on PS2 (CasSceneInGame::DoFirstUpdate). Bit 7 keeps
    // the rain on.
    void SetForceRain(bool force) { mFlags.setFlag(7, force); }
};

// Wii: GetWeatherManager__Fv (game/animation), inlined on PS2.
inline WeatherManager *GetWeatherManager()
{
    return Globs::pWeatherManager;
}

#endif
