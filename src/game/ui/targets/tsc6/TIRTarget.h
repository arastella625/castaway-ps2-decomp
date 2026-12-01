#ifndef GAME_UI_TARGETS_TSC6_TIRTARGET_H
#define GAME_UI_TARGETS_TSC6_TIRTARGET_H

#include "common/types.h"

// Wii: TIRTarget, the screen transition movie. Only the functions decompiled so far are
// declared, as plain member functions; the fields are only the ones they touch. The Wii's
// bytes at 0xBC to 0xC0 are words here. The names are ours, from the movie variables that
// SetVariable takes.
class TIRTarget {
public:
    u8 pad_0x0[0xa0];
    int mTransInDone;     // 0xa0  TIR_TransInDone
    int mTransOutDone;    // 0xa4  TIR_TransOutDone
    int mTransInProgress; // 0xa8  TIR_TransInProgress
    int mLoaded;          // 0xac  TIR_Loaded
    int mTransitioning;   // 0xb0  set by TransitionIn and Out, cleared when either is done

    void SetVariable(const char *name, const char *value);
    char *GetVariable(const char *name);
    void TransitionIn();
    void TransitionOut();
};

#endif
