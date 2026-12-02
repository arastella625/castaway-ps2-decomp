#ifndef GAME_UI_TARGETS_TSC5_RSPTARGET_H
#define GAME_UI_TARGETS_TSC5_RSPTARGET_H

#include "common/types.h"

// Wii: RSPTarget, the relationship side panel. Only the functions decompiled so far are
// declared, as plain member functions; the fields are only the ones they touch. Wii offsets
// are 0x1C more (+0x10 more from +0xB8 on).
class RSPTarget {
public:
    u32 pad_0x0[0x22];
    int mExists;  // 0x88  Wii +0xA4, a byte; set when the movie asks RSP_exists. Name ours.
    u32 pad_0x8c[0xb];
    int mHilite;  // 0xb8  Wii +0xC8, the highlighted entry. Name ours.

    char *GetVariable(const char *name); // 0x2E6EE0
};

#endif
