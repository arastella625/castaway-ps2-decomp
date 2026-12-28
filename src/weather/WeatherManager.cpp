#include "weather/WeatherManager.h"
#include "common/EGlobal.h"
#include "engine/core/EEngine.h"
#include "engine/effects/EffectsManager.h"
#include "engine/graphics/ERC.h"
#include "engine/manager/EAnimManager.h"
#include "game/EHouse.h"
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
// 52 of 250 words differ (dr.ps1 aligns 198): `this` and `event` take s3 and s2 where the
// game has s2 and s3, which moves the loads around the second GetRow; and in the earthquake
// loop the game draws the random number before it loads the rate and keeps 0x3F800000 in the
// loop. The logic is complete. Tried: the early tests as one if, as four, the quickdata in a
// local; the random as a local, with the scale as a local, written out, as rates[i] = rates[i] +.
#ifdef NON_MATCHING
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
            const Weather::WindLevelRef *wind = (const Weather::WindLevelRef *)mQuickdata->GetRow(
                mWindLevelTable, ms_szWindLevelNames[event->mWind]);
            const Weather::RainLevelRef *rain = (const Weather::RainLevelRef *)mQuickdata->GetRow(
                mRainLevelTable, ms_szRainLevelNames[event->mRain]);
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
        s16 *amounts = damage.amounts;
        for (int i = 0; i < 4; i++) {
            built[i] += rates[i];
            if (built[i] > 1.0f) {
                any = true;
                f32 whole = floorf(built[i]);
                amounts[i] = (int)whole;
                built[i] -= whole;
            }
        }
        if (any)
            events.push_back(damage);
    }
}
#endif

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
