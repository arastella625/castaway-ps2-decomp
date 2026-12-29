#include "game/AptAux.h"
#include "engine/core/EClockMan.h"

// Wii's names, all of them.
extern EClock *gpClock;    // 0x49AE0C
extern float fDelta;       // 0x49AE08: the length every frame gets, unless it is 0
extern float fFrameTime;   // 0x5294B0
extern float fCurrentTime; // 0x5294B4
extern float fPrevTime;    // 0x5294B8
extern int uFrameTime;     // 0x5294BC
extern int uCurrentTime;   // 0x5294C0
extern int uPrevTime;      // 0x5294C4

int Timer_Init(EClock *clock)
{
    gpClock = clock;
    _pClockMan->Start(clock);
    fCurrentTime = _pClockMan->GetSec(gpClock);
    uCurrentTime = (int)(fCurrentTime * 1000.0f);
    return 1;
}

// A frame longer than half a second, or one that ends before it began, counts as none.
void Timer_StartFrame()
{
    if (fDelta == 0.0f) {
        fPrevTime = fCurrentTime;
        uPrevTime = uCurrentTime;
        fCurrentTime = _pClockMan->GetSec(gpClock);
        uCurrentTime = (int)(fCurrentTime * 1000.0f);
        fFrameTime = fCurrentTime - fPrevTime;
        uFrameTime = uCurrentTime - uPrevTime;
        if (fFrameTime > 0.5f || fFrameTime < 0.0f) {
            fPrevTime = fCurrentTime = _pClockMan->GetSec(gpClock);
            uPrevTime = uCurrentTime = (u32)(fCurrentTime * 1000.0f);
            fFrameTime = fCurrentTime - fPrevTime;
            uFrameTime = uCurrentTime - uPrevTime;
        }
    } else {
        fFrameTime = fDelta;
        uPrevTime = uCurrentTime;
        fCurrentTime += fDelta;
        uCurrentTime = (int)(fCurrentTime * 60.0f);
        uFrameTime = uCurrentTime - uPrevTime;
    }
}

int Timer_GetTicks()
{
    return uFrameTime;
}
