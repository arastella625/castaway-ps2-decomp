#include "engine/core/EClockMan.h"

// Wii's names; both are file statics there.
extern EClock *gpClock;     // 0x49AE0C
extern f32 fCurrentTime;    // 0x5294B4  seconds
extern int uCurrentTime;    // 0x5294C0  milliseconds

bool Timer_Init(EClock *clock)
{
    gpClock = clock;
    _pClockMan->Start(gpClock);
    fCurrentTime = _pClockMan->GetSec(gpClock);
    uCurrentTime = (int)(fCurrentTime * 1000.0f);
    return true;
}
