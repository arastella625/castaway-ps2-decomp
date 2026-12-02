#ifndef GAME_UI_TARGETS_TSC5_PPCTARGET_H
#define GAME_UI_TARGETS_TSC5_PPCTARGET_H

#include "common/types.h"

// Wii: PPCTarget, the pet point converter. Only the functions decompiled so far are declared,
// as plain member functions; the fields are only the ones they touch.
class PPCTarget {
public:
    u8 pad_0x0[0xb8];
    int mPetPoints; // 0xb8  Wii +0xC8; the name is ours

    int SimoleonsToConvert();
    char *GetVariable(const char *name); // 0x2D1CA8
};

#endif
