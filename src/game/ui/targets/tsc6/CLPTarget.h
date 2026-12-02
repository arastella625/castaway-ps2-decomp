#ifndef GAME_UI_TARGETS_TSC6_CLPTARGET_H
#define GAME_UI_TARGETS_TSC6_CLPTARGET_H

#include "common/types.h"

// Wii: CLPTarget, the clothing picker (its movie's variables are BBS_). Only the functions
// decompiled so far are declared, as plain member functions; the fields are only the ones
// they touch.
class CLPTarget {
public:
    u32 pad_0x0[0x23];
    int mSelection; // 0x8c  Wii +0xA8, the entry the grid starts on. Name ours.

    char *GetVariable(const char *name); // 0x2EBEC8
};

#endif
