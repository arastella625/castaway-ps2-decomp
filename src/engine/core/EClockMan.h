#ifndef ENGINE_CORE_ECLOCKMAN_H
#define ENGINE_CORE_ECLOCKMAN_H

#include "common/types.h"

// Wii: EClock, a starting time. 8 bytes here: EEngine holds two, at 0x10 and 0x18. Not to be
// included with game/simulator/core/SoundPlayer.h, which has its own view of these two classes.
class EClock {
public:
    u32 mStart[2];

    f32 GetSec();
};

// Wii: EClockMan, the interface of the clock manager (ENgcClockMan there). Slots in the Wii's
// order; EEngine calls all of these but GetSecDouble.
class EClockMan {
public:
    virtual ~EClockMan();
    virtual void Init() = 0;
    virtual void Update() = 0;
    virtual void Start(EClock *clock) = 0;
    virtual f32 GetSec(EClock *clock) = 0;
    virtual double GetSecDouble(EClock *clock) = 0;
};

extern EClockMan *_pClockMan; // 0x4A0678
extern EClock _sysclock;      // 0x57B2E8

inline f32 EClock::GetSec() { return _pClockMan->GetSec(this); }

#endif
