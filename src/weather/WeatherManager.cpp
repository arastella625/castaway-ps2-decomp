#include "weather/WeatherManager.h"
#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "common/EVecMath.h"
#include "common/ReconBuffer.h"
#include "engine/core/EEngine.h"
#include "engine/effects/EffectsManager.h"
#include "engine/graphics/ERC.h"
#include "engine/manager/EAnimManager.h"
#include "engine/manager/ECharacterManager.h"
#include "engine/manager/EModelManager.h"
#include "game/EHouse.h"
#include "game/level/LightingEntry.h"
#include "game/level/ELightGrid.h"
#include "game/animation/SAnimator2.h"
#include "game/animation/WindTree.h"
#include "weather/RainEffect.h"

// Wii: ERQuickdata::GetRowName<T>(row), inlined on PS2.
static inline const char *GetRowName(ERQuickdata *quickdata, const void *row)
{
    u32 index;
    const ERQTable *table = quickdata->findRow(row, &index);
    if (table && table->field_0x8)
        return ((const char **)table->field_0x8)[index];
    return 0;
}

// Back to the other end past either one. A macro in the game: its argument is worked out each time.
// Name ours.
#define Wrap(value, low, high) ((value) < (low) ? (high) : (value) > (high) ? (low) : (value))

// Its arguments are references: with values the compiler tests against -1 (SetCurrentTime).
static inline int Max(const int &a, const int &b) { return a < b ? b : a; }

// Wii: a function; inlined on PS2.
static inline f32 Clamp(f32 value, f32 low, f32 high)
{
    return low <= value ? value <? high : low;
}

// Wii: ERQuickdata::GetRow<T>(table, name, row), inlined on PS2.
template <class T>
static inline void GetRow(ERQuickdata *quickdata, const ERQTable *table, const char *name,
                          const T **row)
{
    const T *found = (const T *)quickdata->GetRow(table, name);
    if (row)
        *row = found;
}

// Wii: ERQuickdata::GetTable<T>(name, table), inlined on PS2.
static inline bool GetTable(ERQuickdata *quickdata, const char *name, const ERQTable **table)
{
    const ERQTable *found = quickdata->GetTable(name);
    if (found) {
        if (table)
            *table = found;
        return true;
    }
    if (table)
        *table = 0;
    return false;
}

// Gives up the windy plants and their animation, loaded or not.
void WeatherManager::DeallocateWindyPlantAssets()
{
    mWindyPlants.clear();
    mFlags.setFlag(5, false);
    mFlags.setFlag(6, false);
    if (mWindyPlantAnimID) {
        _animman.EResourceManager::DelRefAsync(mWindyPlantAnimID, 1);
        mWindyPlantAnimID = 0;
    }
    RELEASE_RESOURCE(mWindyPlantAnim);
}

// Finds the weather's tables, adds up each month's weights over the states, and loads what the
// rain needs for every level, so that it is there when the level changes.
void WeatherManager::Init()
{
    mQuickdata = _quickdataman.AddRef(0xCD23D3F3, 0, 0);
    if (!mQuickdata)
        return;
    GetTable(mQuickdata, "WeatherState", &mStateTable);
    if (mStateTable) {
        for (u32 i = 0; i < mStateTable->count; i++) {
            for (s16 month = 0; month < GameTime::MonthsInAYear; month++)
                mMonthWeightTotals[month] +=
                    ((const WeatherState *)mStateTable->rows)[i].mMonthWeights[month];
        }
    }
    mWorldData = _globals.GetWorldData();
    GetTable(mQuickdata, "RainLevelRef", &mRainLevelTable);
    GetTable(mQuickdata, "WindLevelRef", &mWindLevelTable);
    GetTable(mQuickdata, "FogLevelRef", &mFogLevelTable);
    GetTable(mQuickdata, "WeatherSounds", &mSoundsTable);
    if (mWorldData) {
        if (mWorldData->mRainModelID)
            mRainModel = _modelman.AddRef(mWorldData->mRainModelID, 0, 0);
        if (mWorldData->mRainCharacterID)
            mRainCharacter = _characterman.AddRef(mWorldData->mRainCharacterID, 0, 0);
        for (int level = 0; level < 5; level++) {
            GetRow(mQuickdata, mRainLevelTable, ms_szRainLevelNames[level], &mRain);
            if (mRain->mAnimID)
                mRainAnims[level] = _animman.AddRef(mRain->mAnimID, 0, 0);
        }
    }
    f32 x = Effects::Rand2f();
    mWindDirection.Set(x, Effects::Rand2f(), 0.0f);
}

// Saves or loads the weather. There are always 100 events in the file: the ones there are,
// then empty ones. From version 0x82 on the state, its step and the damage so far follow.
void WeatherManager::DoStream(ReconBuffer *buffer, int version)
{
    if (buffer->IsReading()) {
        ClearWeatherEvents();
        for (int i = 0; i < kMaxWeatherEvents; i++) {
            WeatherEvent event;
            buffer->Recon32((int *)&event.mTime, 1);
            buffer->Recon16((s16 *)&event.mType, 1);
            buffer->Recon8((s8 *)&event.mWind, 1);
            buffer->Recon8((s8 *)&event.mRain, 1);
            AddWeatherEvent(event);
        }
    } else {
        int i;
        for (i = 0; i < GetNumWeatherEvents(); i++) {
            WeatherEvent *event = GetWeatherEvent(i);
            buffer->Recon32((int *)&event->mTime, 1);
            buffer->Recon16((s16 *)&event->mType, 1);
            buffer->Recon8((s8 *)&event->mWind, 1);
            buffer->Recon8((s8 *)&event->mRain, 1);
        }
        s16 noType;
        s8 noLevel;
        int noTime = 0;
        noType = 0;
        noLevel = 0;
        for (; i < kMaxWeatherEvents; i++) {
            buffer->Recon32(&noTime, 1);
            buffer->Recon16(&noType, 1);
            buffer->Recon8(&noLevel, 1);
            buffer->Recon8(&noLevel, 1);
        }
    }
    if (version >= 0x82) {
        int id = 0;
        if (!buffer->IsReading() && mState)
            id = mState->mID;
        buffer->Recon32(&id, 1);
        buffer->Recon32(&mSequenceIndex, 1);
        for (int i = 0; i < 4; i++)
            buffer->ReconFloat(&mDamage[i], 1);
        if (buffer->IsReading()) {
            const WeatherState *state = (const WeatherState *)mQuickdata->GetRow(
                mStateTable, GetWeatherStateName(id));
            if (state && state->mSequences.size() > 0)
                mState = state;
        }
    }
}

// Starts a step of the weather state with this name. With `now` the change is made at once, and
// without it over a while (Update).
void WeatherManager::SetWeatherState(const char *name, int index, bool now)
{
    if (mQuickdata && mStateTable) {
        const WeatherState *state;
        GetRow(mQuickdata, mStateTable, name, &state);
        if (state && state->mSequences.size() > 0) {
            mLastSequence = mSequence;
            mState = state;
            mSequenceIndex = index < 0 ? 0
                : index > mState->mSequences.size() - 1 ? mState->mSequences.size() - 1 : index;
            mSequence = &mState->mSequences[mSequenceIndex];
            mSequenceStart = mTime;
            SetRainLevel(mSequence->mRainLevel);
            SetWindLevel(mSequence->mWindLevel);
            mLightningTime = mSequenceStart + mSequence->mLightningDelay;
            SetTargetGloomLevel(mSequence->mGloomLevel);
            SetCloudLevel(mSequence->mCloudLevel);
            SetFogLevel(mSequence->mFogLevel);
            mFlags.setFlag(0, now);
            if (now)
                SetTransitionVariables(1.0f);
            AddPossibleWeatherEvent(mSequenceStart);
        }
        if (mDamageTime.GetSecondsSinceEpoch() == 0)
            mDamageTime = mTime + 3600;
        if (!mLevelData || mQuakeTime.GetSecondsSinceEpoch() == 0) {
            const Level::LevelData *level = _globals.GetCurrentLevelData();
            mLevelData = level;
            if (level)
                mQuakeTime = mTime + level->mQuakeCheckSeconds;
        }
    }
}

// Stops the weather while no lot is up.
void WeatherManager::Suspend()
{
    mFlags.setFlag(2, true);
    if (mRainEffect) {
        mRainBlend = 0.0f;
        delete mRainEffect;
        mRainEffect = 0;
        SAnimator2::SetIsRaining(false);
        ERLevel *level = _pEngine->GetCurrentLevel();
        if (level)
            level->SetRainBlend(0.0f);
    }
    mFlags.setFlag(3, false);
    mFlags.setFlag(4, false);
    DeallocateWindyPlantAssets();
}

void WeatherManager::Resume(GameTime time)
{
    mSunMoonAdditionalOffset.Set(0.0f);
    mFlags.setFlag(2, false);
    if (mQuickdata && mState)
        SetWeatherState(GetRowName(mQuickdata, mState), mSequenceIndex, false);
    mLevelData = _globals.GetCurrentLevelData();
    if (mLevelData)
        mLevelFlags = mLevelData->mFlags;
    else
        mLevelFlags = 0;
    SetCurrentTime(time);
    TreeBranchManager *branches = TreeBranchManager::GetManager();
    if (branches)
        branches->Reset();
    TreeManager *trees = TreeManager::GetManager();
    if (trees)
        trees->Reset();
}

// Above level 0 this makes the effect that draws the rain, or has the one there change over to
// the level's animation.
void WeatherManager::SetRainLevel(int level)
{
    if (!mWorldData)
        return;
    mRainLevel = level;
    GetRow(mQuickdata, mRainLevelTable, ms_szRainLevelNames[level], &mRain);
    if (mRainLevel) {
        if (mRainEffect)
            mRainEffect->SetRainRate(mRain->mAnimID, 2.0f);
        else
            mRainEffect = new RainEffect(mWorldData->mRainModelID, mWorldData->mRainCharacterID,
                                         mRain->mAnimID);
        if (!mFlags[2] && !mLevelFlags[4])
            SAnimator2::SetIsRaining(true);
        else
            SAnimator2::SetIsRaining(false);
    }
}

void WeatherManager::SetFogLevel(int level)
{
    mFogLevel = level;
    GetRow(mQuickdata, mFogLevelTable, ms_szFogLevelNames[level], &mFog);
    mTargetFogIntensity = mFog->mIntensity;
    mFogColor.Set(mFog->mColor[0], mFog->mColor[1], mFog->mColor[2], 1.0f);
    if (mLevelData) {
        mFogColor.x += mLevelData->mFogColor[0];
        mFogColor.y += mLevelData->mFogColor[1];
        mFogColor.z += mLevelData->mFogColor[2];
    }
    mFogColor.Clamp(0.0f, 1.0f);
}

// Adds an event if the wind or the rain isn't what the last one says. Returns whether it did.
// `time` isn't used: the event gets the time the step began, which is what the caller passes.
bool WeatherManager::AddPossibleWeatherEvent(GameTime time)
{
    bool changed = true;
    WeatherEvent *last = 0;
    if (GetNumWeatherEvents() > 0) {
        last = GetLastWeatherEvent();
        if (last->mWind == (u8)mWindLevel && last->mRain == (u8)mRainLevel)
            changed = false;
    }
    if (changed) {
        WeatherEvent event;
        event.mTime = mSequenceStart;
        if (last && last->mWind == (u8)mWindLevel)
            event.mType = 1;
        else
            event.mType = 0;
        event.mWind = mWindLevel;
        event.mRain = mRainLevel;
        AddWeatherEventInline(event);
    }
    return changed;
}

// Moves the weather on to time. Each call takes at most one step: when the current one has
// run out the next starts, and after the last a new state is chosen. Returns the seconds into
// the step, 0 if it changed.
int WeatherManager::AdvanceTime(GameTime time)
{
    int elapsed = mSequenceStart.GetDeltaSeconds(time) > 0 ? mSequenceStart.GetDeltaSeconds(time) : 0;
    if (elapsed >= mSequence->mSeconds) {
        int next = mSequenceIndex + 1;
        if (next >= mState->mSequences.size())
            ChooseNewWeatherState();
        else
            SetWeatherState(GetRowName(mQuickdata, mState), mSequenceIndex + 1, false);
        mFlags.setFlag(0, false);
        elapsed = 0;
    }
    return elapsed;
}

extern "C" int rand();

// Draws the next weather state. Each state row has a weight per month (counted from the
// game's epoch month); the draw is rand() modulo that month's total, and the first state
// whose running sum passes it is set, from its first step.
// BUG: the loop's test is the table's row count, not the index against it, so only a draw
// under the total ends it. Init makes the totals the sums of the same weights, so it does.
void WeatherManager::ChooseNewWeatherState()
{
    if (mQuickdata && mStateTable) {
        s16 year, month, day, hour, minute, second;
        mTime.GetTimeParts(year, month, day, hour, minute, second);
        int index = month - GameTime::EpochMonth;
        if (index < 0)
            index = 0;
        s16 m = index;
        int roll = rand() % mMonthWeightTotals[m];
        int total = 0;
        int i = 0;
        while (mStateTable->count != 0) {
            total += ((const WeatherState *)mStateTable->rows)[i].mMonthWeights[m];
            if (roll < total) {
                SetWeatherState(mStateTable->field_0x8[i], 0, false);
                return;
            }
            i++;
        }
    }
}

extern "C" float floorf(float x);

// The damage one stretch of weather, from start to end, does on a house: wind and rain by
// the hour, or an earthquake once, each type scaled as the house's level data says. Whole
// points are taken out as they build up, one DamageEvent per hour that has any.
// BUG: the test that should skip an empty stretch is the wrong way round. It returns when end
// is at or after start, which is every stretch the one caller
// (LotManager::ApplyDamageOverTimeOnLotLoad) passes, so no damage is ever added; and with
// end before start the hours would be negative and still give none, save an earthquake's.
void WeatherManager::GetDamageEvents(WeatherEvent *event, GameTime start, GameTime end,
    int house, eastl::vector<Weather::DamageEvent, eastl::allocator> &events)
{
    if (!event || end >= start || event->mWind >= 5 || event->mRain >= 5 || !mQuickdata)
        return;
    const Level::LevelData *level = _globals.GetLevelData(house);
    if (!level)
        return;
    f32 rates[4];
    int hours = 0;
    memset(rates, 0, sizeof(rates));
    switch (event->mType) {
    case 0:
    case 1:
        if (!level->mFlags[9]) {
            hours = start.GetDeltaSeconds(end) / GameTime::SecondsInAnHour;
            const Weather::WindLevelRef *wind;
            GetRow(mQuickdata, mWindLevelTable, ms_szWindLevelNames[event->mWind], &wind);
            const Weather::RainLevelRef *rain;
            GetRow(mQuickdata, mRainLevelTable, ms_szRainLevelNames[event->mRain], &rain);
            for (int i = 0; i < 4; i++) {
                f32 scale = 1.0f;
                if (level)
                    scale = level->mDamageScale[i];
                rates[i] += wind->mDamage[i] * scale;
                rates[i] += rain->mDamage[i] * scale;
            }
        }
        break;
    case 2:
        if (!level->mFlags[10]) {
            for (int i = 0; i < 3; i++) {
                if (mWorldData && i < mWorldData->mQuakeDamage.size()) {
                    hours = 1;
                    rates[i] += Effects::Rand2f() * mWorldData->mQuakeDamage[i];
                }
            }
        }
        break;
    }
    f32 built[4];
    memset(built, 0, sizeof(built));
    for (int hour = 0; hour < hours; hour++) {
        Weather::DamageEvent damage;
        bool any = false;
        for (int i = 0; i < 4; i++) {
            built[i] += rates[i];
            if (built[i] > 1.0f) {
                any = true;
                f32 whole = floorf(built[i]);
                damage.amounts[i] = (int)whole;
                built[i] -= whole;
            }
        }
        if (any)
            events.push_back(damage);
    }
}

// Draws the rain, sets the fog, and lets the lightning fade in small random steps.
void WeatherManager::Draw(ERC *erc)
{
    if (mFlags[2])
        return;
    if (mRainEffect && !mLevelFlags[4])
        mRainEffect->Draw(erc);
    if (!mLevelFlags[8])
        erc->SetFogValues(mFogIntensity, mFogColor);
    if (mLightningLevel > 0.0f) {
        f32 step = Effects::Rand2f() * -0.075f + -0.075f;
        f32 chance = Effects::Rand2f();
        f32 speed = gSimulator && !mFlags[7] ? gSimulator->GetSpeedMultiplier()
                                             : mLightningSpeedMultiplier;
        if (chance < 0.25f && speed <= 1.0f)
            step = -step * 0.5f;
        f32 level = mLightningLevel + step * speed;
        if (0.0f <= level)
            level = level <? 1.0f;
        else
            level = 0.0f;
        mLightningLevel = level;
    }
}

void WeatherManager::Reset()
{
    SetCurrentTime(GameTime::GetGameStartTime());
    ClearWeatherEvents();
    ResetDamageAccumulation();
    SetToDefaultWeather();
}

int WeatherManager::GetNumWeatherSequences(const char *name)
{
    const WeatherState *state;
    GetRow(mQuickdata, mStateTable, name, &state);
    if (state && state->mSequences.size() > 0)
        return state->mSequences.size();
    return 0;
}

// BUG: as in ChooseNewWeatherState, the loop's test is the table's row count alone, so an id
// that no state has never ends it.
const char *WeatherManager::GetWeatherStateName(int id)
{
    if (mQuickdata && mStateTable) {
        for (int i = 0; mStateTable->count != 0; i++) {
            if (((const WeatherState *)mStateTable->rows)[i].mID == id)
                return mStateTable->field_0x8[i];
        }
    }
    return 0;
}

int WeatherManager::GetWeatherState() const
{
    if (mState)
        return mState->mID;
    return 0;
}

void WeatherManager::SetToDefaultWeather()
{
    SetWeatherState("clear", 0, false);
}

void WeatherManager::SetCurrentTime(const GameTime &time)
{
    if (time.mSeconds < mTime.mSeconds) {
        int delta = mTime.mSeconds - time.mSeconds;
        mSequenceStart.mSeconds = Max(mSequenceStart.mSeconds - delta, 0);
    }
    mTime = time;
    SetWaitTimes();
}

// Has everything that waits for a time start again from now.
void WeatherManager::SetWaitTimes()
{
    mNextWindTime = mTime;
    mLightningTime = mTime;
    mDamageTime = mTime + 3600;
    mQuakeTime = mTime;
    field_0x438 = mTime;
    field_0x4b0 = mTime;
}

void WeatherManager::SetLevelData(int house)
{
    mLevelData = _globals.GetLevelData(house);
    if (mLevelData)
        mLevelFlags = mLevelData->mFlags;
    else
        mLevelFlags = 0;
}

void WeatherManager::ResetDamageAccumulation()
{
    for (int i = 0; i < 4; i++)
        mDamage[i] = 0.0f;
}

int WeatherManager::GetWindLevelForAmbientSound() const
{
    if (mFlags[2] || mLevelFlags[0])
        return 0;
    return mWindLevel;
}

void WeatherManager::SetWindLevel(int level)
{
    int last = mWindLevel;
    mWindLevel = level;
    GetRow(mQuickdata, mWindLevelTable, ms_szWindLevelNames[level], &mWind);
    mNextWindTime = mTime + mWind->mSeconds;
    ChangeWind();
    if (!mFlags[5] || last != mWindLevel)
        LoadWindyPlants();
}

bool WeatherManager::IsRaining() const
{
    if (!mFlags[2] && !mLevelFlags[4] && mRainLevel)
        return true;
    return false;
}

int WeatherManager::GetRainLevelForAmbientSound() const
{
    if (mFlags[2] || mLevelFlags[4])
        return 0;
    return mRainLevel;
}

void WeatherManager::SetGloomLevel(f32 level)
{
    mTargetGloomLevel = level;
    mGloomLevel = level;
}

void WeatherManager::SetTargetGloomLevel(f32 level)
{
    mTargetGloomLevel = level;
}

void WeatherManager::SetCloudLevel(int level)
{
    mCloudLevel = level;
}

WeatherManager::WeatherEvent *WeatherManager::GetWeatherEvent(int index)
{
    return &mEvents[(mFirstEvent + index) % kMaxWeatherEvents];
}

void WeatherManager::ClearWeatherEvents()
{
    memset(mEvents, 0, sizeof(mEvents));
    mFirstEvent = 0;
    mNumWeatherEvents = 0;
}

void WeatherManager::AddWeatherEvent(const WeatherEvent &event)
{
    AddWeatherEventInline(event);
}

void WeatherManager::DeallocateSunMoon()
{
    mFlags.setFlag(3, false);
    mFlags.setFlag(4, false);
}

// Asks for the animation the plants play at this wind level.
void WeatherManager::LoadWindyPlants()
{
    if (mWindyPlantAnimID) {
        _animman.EResourceManager::DelRefAsync(mWindyPlantAnimID, 1);
        mWindyPlantAnimID = 0;
    }
    RELEASE_RESOURCE(mWindyPlantAnim);
    if (!mLevelFlags[1]) {
        mWindyPlantAnimID = mWind->mPlantAnimID;
        if (mWindyPlantAnimID)
            _animman.EResourceManager::AddRefAsync(mWindyPlantAnimID);
    }
}

// An earthquake: the simulator is told, the next damage is put off, each kind of damage gets a
// random share of the most a quake does, and the weather's list gets the quake and, after it,
// the wind and rain as they were.
void WeatherManager::TriggerEarthquakeEffect()
{
    if (mLevelFlags[10] || !gSimulator)
        return;
    BitFlags<u16> flags = gSimulator->GetGlobal(0x2c);
    flags.setFlag(1, true);
    gSimulator->SetGlobal(0x2c, flags);
    WeatherEvent event;
    event.mType = 2;
    event.mTime = mTime;
    for (int i = 0; i < 3; i++) {
        if (mWorldData && i < mWorldData->mQuakeDamage.size())
            mDamage[i] += Effects::Rand2f() * mWorldData->mQuakeDamage[i];
    }
    mDamageTime = mTime + mWorldData->mQuakeSeconds;
    AddWeatherEventInline(event);
    event.mTime = mTime;
    event.mType = 0;
    event.mWind = mWindLevel;
    event.mRain = mRainLevel;
    AddWeatherEventInline(event);
}

// Moves gloom, fog and rain on from the last step's values to this one's. `progress` goes from
// 0 to 1.
void WeatherManager::SetTransitionVariables(f32 progress)
{
    f32 gloom = 0.0f;
    int rainLevel = mSequence->mRainLevel;
    f32 fog = 0.0f;
    if (mLastSequence) {
        gloom = mLastSequence->mGloomLevel;
        rainLevel = mLastSequence->mRainLevel;
        const Weather::FogLevelRef *last;
        GetRow(mQuickdata, mFogLevelTable, ms_szFogLevelNames[mLastSequence->mFogLevel], &last);
        fog = last->mIntensity;
    }
    f32 gloomChange = mTargetGloomLevel - gloom;
    if (mLevelFlags[6])
        mGloomLevel = 0.0f;
    else if (mGloomLevel != mTargetGloomLevel)
        mGloomLevel = gloom + gloomChange * progress;
    f32 intensity = fog + (mTargetFogIntensity - fog) * progress;
    mFogIntensity = intensity;
    if (mLevelData) {
        intensity += mLevelData->mFogIntensity;
        if (0.0f <= intensity)
            intensity = intensity <? 1.0f;
        else
            intensity = 0.0f;
        mFogIntensity = intensity;
    }
    if (mRainEffect) {
        if (mLevelFlags[4]) {
            mRainBlend = 0.0f;
            SAnimator2::SetIsRaining(false);
        } else if (mRainLevel == 0) {
            mRainBlend = 1.0f - progress;
            if (progress >= 1.0f) {
                delete mRainEffect;
                mRainEffect = 0;
                SAnimator2::SetIsRaining(false);
                mRainBlend = 0.0f;
            }
        } else if (rainLevel != 0) {
            mRainBlend = 1.0f;
        } else {
            mRainBlend = progress;
        }
    } else {
        mRainBlend = 0.0f;
    }
    _pEngine->GetCurrentLevel()->SetRainBlend(mRainBlend);
}

extern "C" int rand();

// Once the level is there, collects its windy plants, each with a random place in the animation
// to start at. Then waits for the animation.
void WeatherManager::UpdateWindyPlantAssetLoad()
{
    if (!mFlags[5]) {
        ERLevel *level = _pEngine->GetCurrentLevel();
        if (!level || !level->MidLotInitDone())
            return;
        mWindyPlants.clear();
        eastl::vector<EMidLotInstance *, eastl::allocator> instances =
            eastl::vector<EMidLotInstance *, eastl::allocator>(eastl::allocator());
        level->GetAllMidLotInstances(9, instances);
        for (EMidLotInstance **it = instances.begin(); it != instances.end(); ++it) {
            WindyPlantInfo info;
            info.mInstance = *it;
            info.mStart = rand() % 10;
            mWindyPlants.push_back(info);
        }
        mFlags.setFlag(5, true);
    }
    if (mWindyPlantAnimID) {
        mWindyPlantAnim = _animman.GetRef(mWindyPlantAnimID);
        if (mWindyPlantAnim) {
            mWindyPlantAnimID = 0;
            mFlags.setFlag(6, true);
        }
    }
}

static inline EVec3 Rotate(const EVec3 &v, const EMat4 &mat)
{
    return EVec3(v.x * mat.m[0][0] + v.y * mat.m[1][0] + v.z * mat.m[2][0],
                 v.x * mat.m[0][1] + v.y * mat.m[1][1] + v.z * mat.m[2][1],
                 v.x * mat.m[0][2] + v.y * mat.m[1][2] + v.z * mat.m[2][2]);
}

static inline f32 ClampSpeed(f32 value, const f32 &low, const f32 &high)
{
    return value < low ? low : value <? high;
}

static inline EVec3 VectorRotate(const EMat4 &mat, const EVec3 &v)
{
    EVec3 out(v.x * mat.m[0][0] + v.y * mat.m[1][0] + v.z * mat.m[2][0],
              v.x * mat.m[0][1] + v.y * mat.m[1][1] + v.z * mat.m[2][1],
              v.x * mat.m[0][2] + v.y * mat.m[1][2] + v.z * mat.m[2][2]);
    return out;
}

// A new wind speed and direction, each a random step from the last.
void WeatherManager::ChangeWind()
{
    if (mLevelFlags[0]) {
        mWindSpeed = 0.0f;
        mWindDirection = EVec3(0.0f, 1.0f, 0.0f);
    } else {
        f32 change = mWind->mSpeedChange;
        mWindSpeed += 2.0f * Effects::Rand2f() * change - change;
        mWindSpeed = ClampSpeed(mWindSpeed, mWind->mMinSpeed, mWind->mMaxSpeed);
        f32 turn = mWind->mTurn;
        f32 angle = 2.0f * Effects::Rand2f() * turn - turn;
        EMat4 mat;
        mat.RotateZ(angle);
        mWindDirection = VectorRotate(mat, mWindDirection);
        Normalize(mWindDirection);
    }
    if (mRainEffect)
        mRainEffect->SetWindAcceleration();
}

// Runs the weather's clock: the state's steps, lightning, wind, earthquakes, damage, the rain and the
// sky. A time before the last one starts all the waits again.
void WeatherManager::Update(const GameTime &time)
{
    if (mFlags[2])
        return;
    if (time < mTime) {
        int delta = mTime.mSeconds - time.mSeconds;
        mTime = time;
        SetWaitTimesInline();
        mSequenceStart.mSeconds = Max(mSequenceStart.mSeconds - delta, 0);
    } else {
        mTime = time;
    }
    if (!mSequence)
        SetWeatherState("clear", 0, false);
    if (!mSequence)
        return;
    int elapsed = AdvanceTime(mTime);
    if (elapsed > 0 && elapsed < mSequence->mTransitionSeconds) {
        SetTransitionVariables((f32)elapsed / mSequence->mTransitionSeconds);
    } else if (!mFlags[0]) {
        SetTransitionVariables(1.0f);
        mFlags.setFlag(0, true);
    }
    if (mSequence->mLightningDelay > 0 && mSequence->mLightningChance > 0.0f && mTime >= mLightningTime) {
        mLightningTime = mTime + (int)(mSequence->mLightningDelay *
            (Effects::Rand2f() / mLightningRateMultiplier));
        f32 chance = Effects::Rand2f();
        if (mRainBlend > 0.75f && chance < mSequence->mLightningChance)
            TriggerLightningEffect();
    }
    const Weather::WindLevelRef *wind = mWind;
    if (wind->mSeconds > 0 && mTime >= mNextWindTime) {
        mNextWindTime = mTime + wind->mSeconds;
        ChangeWind();
    }
    if (mWindyPlantAnimID)
        UpdateWindyPlantAssetLoad();
    if (mFlags[6])
        StartWindyPlantAnimation();
    if (elapsed > 0 && mLevelData && mTime >= mQuakeTime) {
        const Level::LevelData *level = _globals.GetCurrentLevelData();
        mLevelData = level;
        if (level) {
            mQuakeTime = mTime + level->mQuakeCheckSeconds;
            if (Effects::Rand2f() < mLevelData->mQuakeChance)
                TriggerEarthquakeEffect();
        }
    }
    if (mTime >= mDamageTime) {
        int hours;
        if ((mTime.mSeconds - mDamageTime.mSeconds) / GameTime::SecondsInAnHour > 0)
            hours = (mTime.mSeconds - mDamageTime.mSeconds) / GameTime::SecondsInAnHour;
        else
            hours = 1;
        mDamageTime = mTime + 3600;
        if (!mLevelFlags[9] && gSimulator && _globals.mHouse) {
            for (; hours > 0; hours--)
                ApplyGlobalDamage();
        }
    }
    if (mRainEffect) {
        mRainEffect->Update();
        if (!mLevelFlags[4])
            mRainEffect->DoAnimation();
    }
    if (mTime >= field_0x438) {
        field_0x438 = mTime + 15;
        UpdateSunMoon();
    }
}

// Starts the wind's animation on every plant, each at a place of its own, and lets go of it.
void WeatherManager::StartWindyPlantAnimation()
{
    if (mFlags[6] && mWindyPlantAnim) {
        if (mLevelFlags[1]) {
            RELEASE_RESOURCE(mWindyPlantAnim);
            mFlags.setFlag(6, false);
        } else {
            for (WindyPlantInfo *it = mWindyPlants.begin(); it != mWindyPlants.end(); ++it) {
                EAnimController *anims = it->mInstance->GetAnimController();
                EACTrack *track = anims->SetTrackAnim((eTrackFlags)1, mWindyPlantAnim->GetResId(), 0,
                    0.0f, 0);
                if (track)
                    anims->SetTrackPos(track, it->mStart * 0.1f, true);
            }
            RELEASE_RESOURCE(mWindyPlantAnim);
            mFlags.setFlag(6, false);
        }
    }
}

// An hour's damage from the wind and the rain. The skin's share only counts while the sun is up.
void WeatherManager::ApplyGlobalDamage()
{
    if (mLevelFlags[9] || !gSimulator || !_globals.mHouse)
        return;
    Weather::DamageEvent damage;
    bool any = false;
    for (int i = 0; i < 4; i++) {
        if (i == 3 && (mTime >= mSunsetTime || mTime < mSunriseTime))
            continue;
        f32 scale = 1.0f;
        if (mLevelData)
            scale = mLevelData->mDamageScale[i];
        mDamage[i] += mRain->mDamage[i] * scale;
        mDamage[i] += mWind->mDamage[i] * scale;
        if (mDamage[i] >= 1.0f) {
            any = true;
            f32 whole = floorf(mDamage[i]);
            damage.amounts[i] = (int)whole;
            mDamage[i] -= whole;
        }
    }
    if (any)
        gSimulator->ApplyGlobalDamage(damage);
}

// Puts the sun and the moon in the sky: the time from rise to set gives the pitch, the day the yaw,
// and both go round the lot on an ellipse.
// A macro in the game, all on the division's line. Name ours.
#define Clamp01(value) ((value) >= 0.0f ? (value) <? 1.0f : 0.0f)

void WeatherManager::UpdateSunMoon()
{
    if (mLevelFlags[11])
        return;
    const Level::LightingSequence *lighting = _globals.GetCurrentHouseLightingSequence();
    if (!lighting)
        return;
    s16 year, month, day, hour, minute, second;
    mTime.GetTimeParts(year, month, day, hour, minute, second);
    mCurrentMonth = month - GameTime::EpochMonth;
    mCurrentDay = day - GameTime::EpochDay;
    mCurrentHour = hour - GameTime::EpochHour;
    mCurrentMinute = minute - GameTime::EpochMinute;
    mMonthData = &mWorldData->mMonths[mCurrentMonth];
    mDayData = &mWorldData->mDays[mCurrentDay];
    int last = 0;
    int next = 0;
    lighting->GetIndices((f32)(hour * GameTime::SecondsInAnHour + minute * GameTime::SecondsInAMinute +
                               second) / GameTime::SecondsInAnHour,
                         mSunrise, mSunset, last, next);
    const Level::LightingEntry &entry = lighting->mEntries[next];
    if (mTime >= field_0x4b0) {
        field_0x4b0 = mTime + SECONDS_BETWEEN_MOON_PHASE_UPDATE;
        mMoonData = mDayData;
        mMoonPhase = mMoonData->mMoonPhase;
        CalculateMoonData(year, month, day);
        CalculateSunData(year, month, day);
    }
    if (entry.mFlags[0]) {
        if (!mFlags[3]) {
            CalculateSunData(year, month, day);
            mFlags.setFlag(3, true);
            mFlags.setFlag(4, false);
        }
    } else if (!mFlags[4]) {
        CalculateMoonData(year, month, day);
        mFlags.setFlag(3, false);
        mFlags.setFlag(4, true);
    }
    int length = mSunsetTime.mSeconds - mSunriseTime.mSeconds;
    int passed = mTime.mSeconds - mSunriseTime.mSeconds;
    if (length > 0) {
        f32 part = Clamp01((f32)passed / (f32)length);
        mSunPitch = 1.57079637f - sinf(part * 3.14159274f) * 1.57079637f;
        if (part < 0.5f)
            mSunYaw = mSunAngle * 0.0174532943f;
        else
            mSunYaw = mSunAngle * 0.0174532943f + 3.14159274f;
    }
    length = mMoonsetTime.mSeconds - mMoonriseTime.mSeconds;
    passed = mTime.mSeconds - mMoonriseTime.mSeconds;
    if (length > 0) {
        f32 part = Clamp01((f32)passed / (f32)length);
        mMoonPitch = 1.57079637f - sinf(part * 3.14159274f) * 1.57079637f;
        if (part < 0.5f)
            mMoonYaw = mMoonAngle * 0.0174532943f;
        else
            mMoonYaw = mMoonAngle * 0.0174532943f + 3.14159274f;
    }
    f32 sizeY = gFixedWorld->GetYSize() + 1.0f;
    f32 sizeX = gFixedWorld->GetXSize() + 1.0f;
    f32 centreY = sizeY * 0.5f;
    f32 centreX = sizeX * 0.5f;
    f32 sinYaw, cosYaw, sinPitch, cosPitch;
    Effects::SinCosf(mSunYaw, sinYaw, cosYaw);
    Effects::SinCosf(mSunPitch, sinPitch, cosPitch);
    mSunPosition.x = sinPitch * (cosYaw * 100.0f) + centreY;
    mSunPosition.y = sinPitch * (sinYaw * 100.0f) + centreX;
    mSunPosition.z = cosPitch * 50.0f;
    if (mLevelData)
        mSunPosition.z += mLevelData->mSkyHeight;
    mSunPosition += mSunMoonAdditionalOffset;
    mSunDirection = -mSunPosition;
    Normalize(mSunDirection);
    Effects::SinCosf(mMoonYaw, sinYaw, cosYaw);
    Effects::SinCosf(mMoonPitch, sinPitch, cosPitch);
    mMoonPosition.x = sinPitch * (cosYaw * 100.0f) + centreY;
    mMoonPosition.y = sinPitch * (sinYaw * 100.0f) + centreX;
    mMoonPosition.z = cosPitch * 50.0f;
    if (mLevelData)
        mMoonPosition.z += mLevelData->mSkyHeight;
    mMoonPosition += mSunMoonAdditionalOffset;
    mMoonDirection = -mMoonPosition;
    Normalize(mMoonDirection);
    ERLevel *level = _pEngine->GetCurrentLevel();
    if (level)
        level->GetLightGrid()->SetOutdated(true);
}

// When the sun rises and sets on a day, and the angle it does so at: between this month's numbers and
// the next's, by how much of the month is left.
void WeatherManager::CalculateSunData(s16 year, s16 month, s16 day)
{
    s16 nextMonth = Wrap(mCurrentMonth + 1, 0, GameTime::MonthsInAYear - GameTime::EpochMonth);
    const Level::MonthData &next = mWorldData->mMonths[nextMonth];
    f32 left = (f32)(GameTime::DaysInAMonth - mCurrentDay) / GameTime::DaysInAMonth;
    f32 gone = 1.0f - left;
    mSunrise = mMonthData->mSunrise * left + next.mSunrise * gone;
    mSunset = mMonthData->mSunset * left + next.mSunset * gone;
    mSunAngle = mMonthData->mSunAngle * left + next.mSunAngle * gone;
    const Level::LightingSequence *lighting = _globals.GetCurrentHouseLightingSequence();
    if (lighting) {
        f32 sunrise = lighting->mEntries[lighting->mSunrise].mTime + mSunrise;
        f32 sunset = lighting->mEntries[lighting->mSunset].mTime + mSunset;
        int hour = GameTime::SecondsInAnHour;
        int sunriseSeconds = (int)(sunrise * hour);
        mSunriseTime.SetTime(year, month, day, GameTime::EpochHour, GameTime::EpochMinute,
                             GameTime::EpochSecond);
        mSunsetTime = mSunriseTime;
        mSunriseTime.mSeconds += sunriseSeconds;
        mSunsetTime.mSeconds += (int)(sunset * hour);
        ERLevel *level = _pEngine->GetCurrentLevel();
        if (level)
            level->SetSunTimes(mSunrise, mSunset);
    }
}

// When the moon rises and sets on a day: it is up for twelve hours.
void WeatherManager::CalculateMoonData(s16 year, s16 month, s16 day)
{
    if (!mMoonData) {
        field_0x4b0 = mTime + SECONDS_BETWEEN_MOON_PHASE_UPDATE;
        mMoonData = mDayData;
        mMoonPhase = mMoonData->mMoonPhase;
    }
    int hour = GameTime::SecondsInAnHour;
    int moonrise = (int)((mMoonData->mMoonrise + mSunset) * hour);
    mMoonriseTime.SetTime(year, month, day, GameTime::EpochHour, GameTime::EpochMinute,
                          GameTime::EpochSecond);
    mMoonriseTime.mSeconds += moonrise;
    mMoonsetTime = mMoonriseTime;
    mMoonsetTime.mSeconds += hour * 12;
    mMoonAngle = mMoonData->mMoonAngle;
}

WeatherManager::WeatherManager()
    : mQuickdata(0), mStateTable(0), mWindLevelTable(0), mRainLevelTable(0), mFogLevelTable(0),
      mSoundsTable(0), mWorldData(0), mCurrentMonth(0), mCurrentDay(0), mCurrentHour(0),
      mCurrentMinute(0), mMonthData(0), mDayData(0), mState(0), mSequence(0), mLastSequence(0),
      mSequenceIndex(0), mWind(0), mWindLevel(0), mWindSpeed(0.0f), mRain(0), mRainLevel(0),
      mRainBlend(0.0f), mRainEffect(0), mLightningLevel(0.0f), mLightningSpeedMultiplier(1.0f),
      mLightningRateMultiplier(1.0f), mTargetGloomLevel(0.0f), mGloomLevel(0.0f), mCloudLevel(0), mFog(0),
      mFogLevel(0), mFogIntensity(0.0f), mTargetFogIntensity(0.0f), mFogColor(1.0f),
      mLevelData(0), mFirstEvent(0), mNumWeatherEvents(0), mSunrise(0.0f), mSunset(0.0f), mSunAngle(0.0f),
      mSunPitch(0.0f), mSunYaw(0.0f), mSunPosition(0.0f), mSunDirection(0.0f), mMoonPhase(0), mMoonData(0),
      mMoonPitch(0.0f), mMoonYaw(0.0f), mMoonPosition(0.0f), mMoonDirection(0.0f), mMoonAngle(0.0f),
      mSunMoonAdditionalOffset(0.0f), mWindyPlants(eastl::allocator()), mWindyPlantAnimID(0),
      mWindyPlantAnim(0),
      mMaxOutsideGloomIntensity(0.5f), mMaxSkylightGloomIntensity(0.3f), mRainModel(0), mRainCharacter(0)
{
    for (int i = 0; i < GameTime::MonthsInAYear; i++)
        mMonthWeightTotals[i] = 0;
    ResetDamageAccumulation();
    memset(mEvents, 0, sizeof(mEvents));
    memset(mRainAnims, 0, sizeof(mRainAnims));
}
