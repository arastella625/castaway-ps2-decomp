#ifndef GAME_SIMULATOR_CORE_CTGMICROTIMER_H
#define GAME_SIMULATOR_CORE_CTGMICROTIMER_H

#include "common/types.h"

// The Windows-style counters the PS2 build supplies (a long is 64 bits on the EE; a long long
// would be 128). The frequency is the constant 0x3F0D;
// asking for it returns 1. Wii's names.
int QueryPerformanceFrequency(long *frequency); // 0x19E1A8
void QueryPerformanceCounter(long *count);      // 0x19E1B8

// Wii: CTGMicroTimer, a stopwatch on the performance counter (0x1C bytes). The game times
// ObjectFolder::FreeUnusedData with one and never reads it. Field names ours.
class CTGMicroTimer {
public:
    long mStart;          // 0x00
    long mStop;           // 0x08
    long mFrequency;      // 0x10
    int mRunning;         // 0x18  Wii a byte

    CTGMicroTimer()
    {
        mStart = 0;
        mStop = 0;
        QueryPerformanceFrequency(&mFrequency);
        mRunning = 0;
    }
    void Start()
    {
        QueryPerformanceCounter(&mStart);
        mRunning = 1;
    }
    void Stop()
    {
        QueryPerformanceCounter(&mStop);
        mRunning = 0;
    }
};

#endif
