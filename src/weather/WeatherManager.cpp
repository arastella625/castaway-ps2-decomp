#include "weather/WeatherManager.h"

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
