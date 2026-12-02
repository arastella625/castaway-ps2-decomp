#ifndef GAME_UI_TARGETS_TSC6_LSMTARGET_H
#define GAME_UI_TARGETS_TSC6_LSMTARGET_H

#include "common/types.h"

// Wii: LSMTarget, the lot selection map. Only the functions decompiled so far are declared, as
// plain member functions; the fields are only the ones they touch.
class LSMTarget {
public:
    u32 pad_0x0[0x20];
    int mCursorRef; // 0x80  Wii +0xA0, the cursor's visibility reference

    char *GetVariable(const char *name); // 0x2FAA18
    void ResetCursor();                  // 0x2FAAB8
    void SetCursor(u32 x, u32 y);        // 0x2FAB18
    const u16 *GetLotName(int lot);
};

#endif
