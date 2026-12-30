#include "game/simulator/core/CTGMicroTimer.h"
#include "engine/core/EClockMan.h"

// Names ours: the clock these count from, and whether timeGetTime has started it.
extern EClock g_timeClock;      // 0x50FF68
extern int g_timeClockStarted;  // 0x50FF70

int QueryPerformanceFrequency(long *frequency)
{
    *frequency = 0x3f0d;
    return 1;
}

void QueryPerformanceCounter(long *count)
{
    if (!g_timeClockStarted)
        *count = 0;
    else
        *count = (long)(_pClockMan->GetSec(&g_timeClock) * 16141.8720703125f);
}

// Wii's name.
void InitPerformanceCounter()
{
    if (!g_timeClockStarted) {
        _pClockMan->Start(&g_timeClock);
        g_timeClockStarted = 1;
    }
}

// The Windows call: milliseconds, from the first time it was asked.
u32 timeGetTime()
{
    if (!g_timeClockStarted) {
        _pClockMan->Start(&g_timeClock);
        g_timeClockStarted = 1;
        return 0;
    }
    return (int)(_pClockMan->GetSec(&g_timeClock) * 1000.0f);
}
