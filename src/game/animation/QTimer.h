#ifndef GAME_ANIMATION_QTIMER_H
#define GAME_ANIMATION_QTIMER_H

#include "common/types.h"

// Wii: QTimer, a stopwatch on the system clock. Field names ours.
class QTimer {
public:
    f32 mStart; // 0x0
    f32 mLast;  // 0x4  when SetLastTime was called

    QTimer()
    {
        mStart = 0.0f;
        mLast = 0.0f;
    }
    ~QTimer() {}

    // Wii's names; a file that calls one includes engine/core/EClockMan.h.
    inline static f32 RealTime();
    inline f32 SetLastTime();
    f32 GetLastTime() { return mLast - mStart; }
    inline f32 LastTime();
};

#endif
