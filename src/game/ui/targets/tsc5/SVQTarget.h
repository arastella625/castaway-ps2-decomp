#ifndef GAME_UI_TARGETS_TSC5_SVQTARGET_H
#define GAME_UI_TARGETS_TSC5_SVQTARGET_H

#include "common/types.h"

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class SVQTarget {
public:
    u8 pad_0x0[0x88];
    int mExists; // 0x88  set once the movie asks SVQ_exists; the name is ours

    char *GetVariable(const char *name);
    int GetLocalizable(const char *name); // 0x2E7F38
    void SetVariable(const char *a, const char *b);
    void Update();
};

#endif
