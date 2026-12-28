#include "game/simulator/core2/HitMan.h"

int cHitTimer::Shutdown()
{
    mRunning = 0;
    return 1;
}
