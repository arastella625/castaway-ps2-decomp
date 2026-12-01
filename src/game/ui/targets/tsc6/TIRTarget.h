#ifndef GAME_UI_TARGETS_TSC6_TIRTARGET_H
#define GAME_UI_TARGETS_TSC6_TIRTARGET_H

#include "common/types.h"

// Wii: TIRTarget, the screen transition movie. Only the functions decompiled so far are
// declared, as plain member functions; the fields are only the ones they touch. The Wii's
// bytes at 0xBC, 0xBD and 0xC0 are words here.
class TIRTarget {
public:
    u8 pad_0x0[0xa0];
    int field_0xa0;     // 0xa0  cleared by TransitionIn
    int field_0xa4;     // 0xa4  cleared by TransitionOut
    u8 pad_0xa8[8];
    int mTransitioning; // 0xb0  set by both; while set neither starts again. The name is ours.

    void TransitionIn();
    void TransitionOut();
    char *GetVariable(const char *name);
};

#endif
