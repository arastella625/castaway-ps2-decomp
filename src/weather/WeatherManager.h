#ifndef WEATHER_WEATHERMANAGER_H
#define WEATHER_WEATHERMANAGER_H

#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "common/ERQuickdata.h"
#include "common/Vector.h"
#include "game/simulator/core/Lot.h"
#include "common/BitFlags.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/Weather.h"
#include "game/level/LevelData.h"
#include "common/eastl.h"
#include "common/EVec4.h"

class EMidLotInstance;
class EResource;
class ERC;
class RainEffect;

// Wii: WeatherManager (weather/unity), the one instance at Globs::pWeatherManager. Only what
// the decompiled functions use is declared.
class WeatherManager {
public:
    // Wii: Weather::WeatherSequence, one step of a weather state.
    struct WeatherSequence {
        int mSeconds;        // 0x00  how long it lasts. Names ours
        int mTransitionSeconds; // 0x04  how much of that the change to it takes
        int mWindLevel;      // 0x08
        int mRainLevel;      // 0x0c
        int mLightningDelay; // 0x10  seconds from the step's start
        f32 mLightningChance; // 0x14
        f32 mGloomLevel;     // 0x18
        int mCloudLevel;     // 0x1c
        int mFogLevel;       // 0x20
    };
    // Wii: Weather::WeatherState, a quickdata row of 0xC bytes.
    struct WeatherState {
        VECTOR<WeatherSequence> mSequences; // 0x00  Name ours
        // One weight per month, from the game's epoch month: ChooseNewWeatherState draws a
        // state with these, Init sums them into mMonthWeightTotals. Name ours.
        VECTOR<int> mMonthWeights; // 0x04
        u32 mID; // 0x08  what DoStream saves for the state. Name ours
    };

    // Wii: WeatherManager::WeatherEvent, a change of weather in the list of the last 100
    // (AddPossibleWeatherEvent, TriggerEarthquakeEffect). Field names ours.
    struct WeatherEvent {
        GameTime mTime; // 0x00
        u16 mType;      // 0x04  0 the wind changed, 1 only the rain, 2 an earthquake
        u8 mWind;       // 0x06  the wind level then
        u8 mRain;       // 0x07  the rain level then

        WeatherEvent() : mType(0), mWind(0), mRain(0) {}
    };
    enum { kMaxWeatherEvents = 100 }; // name ours

    // Wii: WeatherManager::WindyPlantInfo, a plant that plays an animation in the wind.
    struct WindyPlantInfo {
        EMidLotInstance *mInstance; // 0x00  Names ours
        int mStart;                 // 0x04  0 to 9: tenths of the animation to start at

        WindyPlantInfo() : mInstance(0), mStart(0) {}
    };

    static const char *ms_szWeatherStateNames[]; // 0x49AF68  Wii's names
    static const f32 MAX_WIND_SPEED;             // 0x4DC4E8  100
    static const char *ms_szWindLevelNames[]; // 0x49AF78
    static const char *ms_szRainLevelNames[]; // 0x49AF90
    static const char *ms_szFogLevelNames[];  // 0x49AFB0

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
    s16 mCurrentMonth;                // 0x54  all four from the start of the game
    s16 mCurrentDay;                  // 0x56
    s16 mCurrentHour;                 // 0x58
    s16 mCurrentMinute;               // 0x5a
    f32 mShaderDT;                    // 0x5c
    const Level::MonthData *mMonthData; // 0x60  Names ours, both
    const Level::DayData *mDayData;   // 0x64
    const WeatherState *mState;       // 0x68
    const WeatherSequence *mSequence; // 0x6c
    const WeatherSequence *mLastSequence; // 0x70  the step before. Name ours
    int mSequenceIndex;               // 0x74
    GameTime mSequenceStart;          // 0x78  when the step began. Names ours
    const Weather::WindLevelRef *mWind; // 0x7c  the level's row. Name ours
    int mWindLevel;                   // 0x80  Wii: GetWindLevel
    GameTime mNextWindTime;           // 0x84  when ChangeWind runs next. Name ours
    EVec3 mWindDirection;             // 0x88  Wii: GetWindDirection
    f32 mWindSpeed;                   // 0x94  Wii: GetWindSpeed
    const Weather::RainLevelRef *mRain; // 0x98  the level's row. Name ours
    int mRainLevel;                   // 0x9c  Wii: GetRainLevel
    f32 mRainBlend;                   // 0xa0  Wii: GetRainBlend
    RainEffect *mRainEffect;          // 0xa4  Name ours
    GameTime mLightningTime;          // 0xa8  Name ours
    f32 mLightningLevel;              // 0xac  Wii: GetLightningLevel
    f32 mLightningPitch;              // 0xb0  Wii: GetLightningPitchYaw returns the two
    f32 mLightningYaw;                // 0xb4
    f32 mLightningSpeedMultiplier;    // 0xb8  Wii: SetLightningSpeedMultiplier
    f32 mLightningRateMultiplier;     // 0xbc  Wii: SetLightningRateMultiplier
    f32 mTargetGloomLevel;            // 0xc0  Wii: SetTargetGloomLevel
    f32 mGloomLevel;                  // 0xc4  Wii: GetGloomLevel
    int mCloudLevel;                  // 0xc8
    const Weather::FogLevelRef *mFog; // 0xcc  the level's row. Name ours
    int mFogLevel;                    // 0xd0
    f32 mFogIntensity;                // 0xd4  Wii: GetFogIntensity
    f32 mTargetFogIntensity;          // 0xd8  Name ours
    u32 pad_0xdc;
    EVec4 mFogColor;                  // 0xe0  Wii: GetFogColor
    GameTime mDamageTime;             // 0xf0  when ApplyGlobalDamage runs next. Name ours
    f32 mDamage[4];                   // 0xf4  Wii: ResetDamageAccumulation clears it. Name ours
    const Level::LevelData *mLevelData; // 0x104
    BitFlags<u32> mLevelFlags;        // 0x108  the level data's flags. Names ours
    GameTime mQuakeTime;              // 0x10c  when to try for an earthquake. Name ours
    // The last changes of weather, in a ring from mFirstEvent on. Names ours.
    WeatherEvent mEvents[kMaxWeatherEvents]; // 0x110
    int mFirstEvent;                  // 0x430
    int mNumWeatherEvents;            // 0x434  Wii: GetNumWeatherEvents
    GameTime field_0x438;             // 0x438
    // The next came from CalculateSunData and UpdateSunMoon; the names are ours.
    f32 mSunrise;                     // 0x43c  hours, added to the lighting sequence's
    f32 mSunset;                      // 0x440
    f32 mSunAngle;                    // 0x444  degrees
    GameTime mSunriseTime;            // 0x448
    GameTime mSunsetTime;             // 0x44c
    f32 mSunPitch;                    // 0x450
    f32 mSunYaw;                      // 0x454
    EVec3 mSunPosition;               // 0x458
    EVec3 mSunDirection;              // 0x464
    int mMoonPhase;                   // 0x470  Wii +0x46C
    const Level::DayData *mMoonData;  // 0x474
    GameTime mMoonriseTime;           // 0x478
    GameTime mMoonsetTime;            // 0x47c
    f32 mMoonPitch;                   // 0x480
    f32 mMoonYaw;                     // 0x484
    EVec3 mMoonPosition;              // 0x488
    EVec3 mMoonDirection;             // 0x494
    f32 mMoonAngle;                   // 0x4a0  degrees
    EVec3 mSunMoonAdditionalOffset;   // 0x4a4  SetSunMoonAdditionalOffset
    GameTime field_0x4b0;             // 0x4b0
    eastl::vector<WindyPlantInfo, eastl::allocator> mWindyPlants; // 0x4b4  Name ours
    u32 mWindyPlantAnimID;            // 0x4c4  one that is still loading. Names ours
    EResource *mWindyPlantAnim;       // 0x4c8
    f32 mMaxOutsideGloomIntensity;    // 0x4cc  Wii: GetMaxOutsideGloomIntensity
    f32 mMaxSkylightGloomIntensity;   // 0x4d0  Wii: GetMaxSkylightGloomIntensity
    // What Init loads for the rain and keeps: the model, the skeleton and each level's
    // animation. Names ours.
    EResource *mRainModel;            // 0x4d4
    EResource *mRainCharacter;        // 0x4d8
    EResource *mRainAnims[5];         // 0x4dc

    static int SECONDS_BETWEEN_MOON_PHASE_UPDATE; // 0x529510  Wii's name

    // Wii's names, inlined in MODTarget::GetTimeOfDayDisplayValue.
    bool IsSuspended() const { return mFlags[2]; }
    bool IsSuspendedOutOfLine() const; // 0x123C70  the game's copy, by a second name
    // Wii's names, the last three inlined on PS2 (Motives::Sim).
    bool IsRaining() const;                // 0x356908
    u32 GetRainLevel() const { return mRainLevel; }
    u32 GetWindLevel() const { return mWindLevel; }
    bool IsWindDisabled() const
    {
        bool disabled = false;
        if (IsSuspendedOutOfLine() || mLevelFlags[0])
            disabled = true;
        return disabled;
    }
    // Wii's names, inlined on PS2 (RainEffect::SetWindAcceleration).
    f32 GetWindSpeed() const { return mWindSpeed; }
    const EVec3 &GetWindDirection() const { return mWindDirection; }
    bool IsForceRain() const { return mFlags[7]; }
    // Wii keeps it as a function in simulator/core; PS2 inlines it (MODTarget::GetIsCloudy).
    int GetCloudLevel() const { return mCloudLevel; }
    // Wii: GetWeather, a byte, and SetShaderDT and GetShaderDT; inlined on PS2
    // (ESimsApp::UpdateShaders, CHouseSelectMap::Update).
    u8 GetWeather() const { return *(const u8 *)&mCloudLevel; }
    void SetShaderDT(f32 seconds) { mShaderDT = seconds; }
    f32 GetShaderDT() const { return mShaderDT; }
    // Wii keeps it as a function in tsc6; PS2 inlines it (MODTarget::UpdateMood).
    // Pitch in x, yaw in y; the two fields read as one vector.
    const EVec2 &GetLightningPitchYaw() const { return *(const EVec2 *)&mLightningPitch; }
    int GetMoonPhase() const { return mMoonPhase; }
    // Wii's names; PS2 inlines them all (cXObject::TryRoomEffect).
    int GetWeatherStateSequenceNumber() { return mSequenceIndex; }
    f32 GetWindSpeed() const { return mWindSpeed; }
    void SetWindSpeed(f32 speed) { mWindSpeed = speed; }
    const EVec3 &GetWindDirection() const { return mWindDirection; }
    void SetWindDirection(const EVec3 &direction) { mWindDirection = direction; }
    f32 GetGloomLevel() const { return mGloomLevel; }
    f32 GetFogIntensity() const { return mFogIntensity; }
    void SetFogIntensity(f32 intensity) { mFogIntensity = intensity; }
    // Bit 1 holds the weather as it is.
    int GetWeatherCanChange() const { return mFlags[1] != true; }
    void SetWeatherCanChange(bool canChange) { mFlags.setFlag(1, !canChange); }
    WeatherManager();  // 0x3522E8
    ~WeatherManager(); // 0x352578
    static inline void *operator new(unsigned int size); // GlobsStartup.cpp
    // Wii's name; CreateASimBaseState::Reset calls it at the same place.
    void Suspend(); // 0x353140
    void Update(const class GameTime &time); // 0x353C48  Wii's name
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
    WeatherEvent *GetWeatherEvent(int index);        // 0x3569D8
    // Wii keeps it as a function; PS2 inlines it (SequenceManager::SetupInitialSequenceStage).
    void SetSunMoonAdditionalOffset(const EVec3 &offset) { mSunMoonAdditionalOffset = offset; }
    void SetCurrentTime(const class GameTime &time); // 0x3566C8
    void Init();                           // 0x3528A8, Wii's name
    // Wii's names.
    void DoStream(class ReconBuffer *buffer, int version); // 0x352C48
    void UpdateWindyPlantAssetLoad();      // 0x354F00
    void SetToDefaultWeather(); // 0x3566A0
    int GetNumWeatherEvents() const { return mNumWeatherEvents; } // Wii's name, inlined on PS2
    // Wii: a function in game/cas, inlined on PS2 (CasSceneInGame::DoFirstUpdate). Bit 7 keeps
    // the rain on.
    void SetForceRain(bool force) { mFlags.setFlag(7, force); }
    int GetWindLevelForAmbientSound() const; // 0x3567F0  Wii's names, both
    int GetRainLevelForAmbientSound() const; // 0x356960
    // Wii's names from here on.
    void DeallocateWindyPlantAssets();     // 0x3527F8
    void DeallocateSunMoon();              // 0x356558
    void SetRainLevel(int level);          // 0x353380
    void SetFogLevel(int level);           // 0x3534B8
    bool AddPossibleWeatherEvent(GameTime time); // 0x3535C8
    void Draw(ERC *erc);                   // 0x354248
    void TriggerLightningEffect();         // 0x354588
    void TriggerEarthquakeEffect();        // 0x354730
    void SetTransitionVariables(f32 progress); // 0x3549D0
    void ChangeWind();                     // 0x354C70
    void StartWindyPlantAnimation();       // 0x3550F0
    void ApplyGlobalDamage();              // 0x355208
    void UpdateSunMoon();                  // 0x3553A8
    void CalculateSunData(s16 year, s16 month, s16 day);  // 0x355C90
    void CalculateMoonData(s16 year, s16 month, s16 day); // 0x355EB8
    int GetNumWeatherSequences(const char *name); // 0x3565C8
    const char *GetWeatherStateName(int id);      // 0x356620
    int GetWeatherState() const;           // 0x356680
    void SetWaitTimes();                   // 0x356718
    void SetWaitTimesInline()              // the same, inlined in Update
    {
        mNextWindTime = mTime;
        mLightningTime = mTime;
        mDamageTime = mTime + 3600;
        mQuakeTime = mTime;
        field_0x438 = mTime;
        field_0x4b0 = mTime;
    }
    void SetLevelData(int house);          // 0x356780
    void ResetDamageAccumulation();        // 0x3567C8
    void SetWindLevel(int level);          // 0x356840
    void SetGloomLevel(f32 level);         // 0x3569B0
    void SetTargetGloomLevel(f32 level);   // 0x3569C0
    void SetCloudLevel(int level);         // 0x3569C8
    void ClearWeatherEvents();             // 0x356A08
    void AddWeatherEvent(const WeatherEvent &event); // 0x356A40
    void LoadWindyPlants();                // 0x356AF0
    // memcpy, through pointers without a type so that it stays a call.
    static void Copy(void *to, const void *from, int size) { memcpy(to, from, size); }
    WeatherEvent *EventAt(int index) { return &mEvents[index]; }
    // AddWeatherEvent, also inlined. A full list loses its oldest event.
    void AddWeatherEventInline(const WeatherEvent &event)
    {
        if (mNumWeatherEvents < kMaxWeatherEvents) {
            Copy(EventAt(mFirstEvent + mNumWeatherEvents), &event, sizeof(event));
            mNumWeatherEvents++;
        } else {
            Copy(EventAt((mFirstEvent + mNumWeatherEvents) % kMaxWeatherEvents), &event,
                 sizeof(event));
            mFirstEvent = (mFirstEvent + 1) % kMaxWeatherEvents;
        }
    }
    // Wii keeps these as functions; PS2 inlines them.
    WeatherEvent *GetLastWeatherEvent()
    {
        if (mNumWeatherEvents <= 0)
            return 0;
        int first = mFirstEvent - 1;
        return &mEvents[(first + mNumWeatherEvents) % kMaxWeatherEvents];
    }
};

// Wii: GetWeatherManager__Fv (game/animation), inlined on PS2.
inline WeatherManager *GetWeatherManager()
{
    return Globs::pWeatherManager;
}

#endif
