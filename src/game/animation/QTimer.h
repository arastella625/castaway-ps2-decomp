#ifndef GAME_ANIMATION_QTIMER_H
#define GAME_ANIMATION_QTIMER_H

#include "common/types.h"

// Wii: QTimer, two floats its constructor clears. Names ours.
class QTimer {
public:
    f32 field_0x0; // 0x0
    f32 field_0x4; // 0x4

    QTimer()
    {
        field_0x0 = 0.0f;
        field_0x4 = 0.0f;
    }
    ~QTimer() {}
};

#endif
