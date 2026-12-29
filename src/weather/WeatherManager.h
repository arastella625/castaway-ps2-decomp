#ifndef WEATHER_WEATHERMANAGER_H
#define WEATHER_WEATHERMANAGER_H

#include "common/types.h"
#include "common/EVec3.h"
#include "common/ERQuickdata.h"
#include "common/Vector.h"
#include "game/simulator/core/Lot.h"
#include "common/BitFlags.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/Weather.h"
#include "game/level/LevelData.h"
#include "common/eastl.h"

// Wii: WeatherManager (weather/unity), the one instance at Globs::pWeatherManager. Only what
// the decompiled functions use is declared.
class WeatherManager {
public:
    // Wii: Weather::WeatherSequence, one step of a weather state.
    struct WeatherSequence {
        int mSeconds; // 0x00  how long it lasts. Name ours
    };
    // Wii: Weather::WeatherState, a quickdata row of 0xC bytes.
    struct WeatherState {
        VECTOR<WeatherSequence> mSequences; // 0x00  Name ours
        // One weight per month, from the game's epoch month: ChooseNewWeatherState draws a
        // state with these, Init sums them into mMonthWeightTotals. Name ours.
        VECTOR<int> mMonthWeights; // 0x04
        u32 field_0x8;             // 0x08
    };

    // Wii: WeatherManager::WeatherEvent, a change of weather in the list of the last 100
    // (AddPossibleWeatherEvent, TriggerEarthquakeEffect). Field names ours.
    struct WeatherEvent {
        GameTime mTime; // 0x00
        u16 mType;      // 0x04  0 the wind changed, 1 only the rain, 2 an earthquake
        u8 mWind;       // 0x06  the wind level then
        u8 mRain;       // 0x07  the rain level then
    };

    static const char *ms_szWindLevelNames[]; // 0x49AF78  Wii's names
    static const char *ms_szRainLevelNames[]; // 0x49AF90

    ERQuickdata *mQuickdata;          // 0x00  the table the states are in
    // Wii's Init fills these with GetTable<Weather::WeatherState>, <WindLevelRef>,
    // <RainLevelRef>, <FogLevelRef> and <WeatherSounds>, in that order of offsets below.
    const ERQTable *mStateTable;      // 0x04  Names ours
    const ERQTable *mWindLevelTable;  // 0x08
    const ERQTable *mRainLevelTable;  // 0x0c
    const ERQTable *mFogLevelTable;   // 0x10
    const ERQTable *mSoundsTable;     // 0x14
    const Level::WorldData *mWorldData; // 0x18  EGlobal::GetWorldData's row
    // Per month, the sum of every state's weight (Wii's Init). Name ours.
    int mMonthWeightTotals[12];       // 0x1c
    BitFlags<u32> mFlags;             // 0x4c  AdvanceTime clears bit 0
    GameTime mTime;                   // 0x50  the weather's clock. Name ours
    u32 pad_0x54;
    s16 mCurrentHour;                 // 0x58
    s16 mCurrentMinute;               // 0x5a
    u32 pad_0x5c[3];
    const WeatherState *mState;       // 0x68
    const WeatherSequence *mSequence; // 0x6c
    u32 pad_0x70;
    int mSequenceIndex;               // 0x74
    GameTime mSequenceStart;          // 0x78  when the step began. Names ours
    u32 pad_0x7c;
    u32 mWindLevel; // 0x80  Wii: GetWindLevel
    u32 pad_0x84[6];
    u32 mRainLevel; // 0x9c  Wii: GetRainLevel
    u32 pad_0xa0[10];
    int mCloudLevel; // 0xc8
    u32 pad_0xcc[0xf];
    BitFlags<u32> mDisabled; // 0x108  bit 0 the wind, bit 4 the rain. Name ours
    u32 pad_0x10c[0xca];
    int mNumWeatherEvents; // 0x434  Wii: GetNumWeatherEvents
    u32 pad_0x438[0xe];
    int mMoonPhase; // 0x470  Wii +0x46C
    u32 pad_0x474[0xc];
    EVec3 mSunMoonAdditionalOffset; // 0x4a4  SetSunMoonAdditionalOffset

    // Wii's names, inlined in MODTarget::GetTimeOfDayDisplayValue.
    bool IsSuspended() const { return mFlags[2]; }
    bool IsSuspendedOutOfLine() const; // 0x123C70  the game's copy, by a second name
    // Wii's names, the last three inlined on PS2 (Motives::Sim).
    bool IsRaining() const; // 0x356908
    u32 GetRainLevel() const { return mRainLevel; }
    u32 GetWindLevel() const { return mWindLevel; }
    bool IsWindDisabled() const
    {
        bool disabled = false;
        if (IsSuspendedOutOfLine() || mDisabled[0])
            disabled = true;
        return disabled;
    }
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
    // Wii's name and parameters.
    void GetDamageEvents(WeatherEvent *event, GameTime start, GameTime end, int house,
        eastl::vector<Weather::DamageEvent, eastl::allocator> &events); // 0x353740
    // Wii's name: the nth event kept, oldest first, from a ring of 100 at 0x110.
    WeatherEvent *GetWeatherEvent(int index); // 0x3569D8
    // Wii keeps it as a function; PS2 inlines it (SequenceManager::SetupInitialSequenceStage).
    void SetSunMoonAdditionalOffset(const EVec3 &offset) { mSunMoonAdditionalOffset = offset; }
    void SetCurrentTime(const class GameTime &time); // 0x3566C8
    void DoStream(class ReconBuffer *buffer, int version); // 0x352C48  Wii's name
    void SetToDefaultWeather(); // 0x3566A0
    int GetNumWeatherEvents() const { return mNumWeatherEvents; } // Wii's name, inlined on PS2
    // Wii: a function in game/cas, inlined on PS2 (CasSceneInGame::DoFirstUpdate). Bit 7 keeps
    // the rain on.
    void SetForceRain(bool force) { mFlags.setFlag(7, force); }
    int GetWindLevelForAmbientSound() const; // 0x3567F0  Wii's names, both
    int GetRainLevelForAmbientSound() const; // 0x356960
};

// Wii: GetWeatherManager__Fv (game/animation), inlined on PS2.
inline WeatherManager *GetWeatherManager()
{
    return Globs::pWeatherManager;
}

#endif
