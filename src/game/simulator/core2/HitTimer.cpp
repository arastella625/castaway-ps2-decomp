#include "game/simulator/core2/HitMan.h"

int cHitTimer::Shutdown()
{
    mRunning = 0;
    return 1;
}

int cHitTimer::Update()
{
    if (mRunning)
        mCount++;
    return 1;
}
