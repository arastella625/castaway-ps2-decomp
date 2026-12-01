#ifndef GAME_UI_TARGETS_TSC6_CELTARGET_H
#define GAME_UI_TARGETS_TSC6_CELTARGET_H

#include "common/types.h"

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class CELTarget {
public:
    u8 pad_0x0[0x88];
    int mExists; // 0x88  Wii +0xA4, a byte: set once the movie asks CEL_exists. The name is ours.

    void SetVariable(const char *a, const char *b);
    char *GetVariable(const char *name);
};

#endif
