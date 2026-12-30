#include "weather/WeatherManager.h"
#include "common/EGlobal.h"
#include "engine/effects/EffectsManager.h"

// Wii: ERQuickdata::GetRowName<T>(row), inlined on PS2.
static inline const char *GetRowName(ERQuickdata *quickdata, const void *row)
{
    u32 index;
    const ERQTable *table = quickdata->findRow(row, &index);
    if (table && table->field_0x8)
        return ((const char **)table->field_0x8)[index];
    return 0;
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
