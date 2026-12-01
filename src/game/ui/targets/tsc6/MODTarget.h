#ifndef GAME_UI_TARGETS_TSC6_MODTARGET_H
#define GAME_UI_TARGETS_TSC6_MODTARGET_H

#include "common/types.h"

// Wii: MODTarget, the HUD's mood panel. Only the functions decompiled so far are declared, as
// plain member functions; the fields are only the ones they touch.
class MODTarget {
public:
    u8 pad_0x0[0x8c];
    int mMoodShown; // 0x8c  Wii +0xA5, a byte; the name is ours

    void SetVariable(const char *a, const char *b);
    void Update();
    void ShowMood();
    void HideMood();
    int MapBarToCatalogRating(int bar);
};

#endif
