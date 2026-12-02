#ifndef GAME_UI_TARGETS_TSC6_LSMTARGET_H
#define GAME_UI_TARGETS_TSC6_LSMTARGET_H

#include "common/types.h"

class BString2;

// Wii: LSMTarget, the lot selection map. Only the functions decompiled so far are declared, as
// plain member functions; the fields are only the ones they touch.
class LSMTarget {
public:
    u32 pad_0x0[0x20];
    int mCursorRef; // 0x80  Wii +0xA0, the cursor's visibility reference
    u32 pad_0x84[0x27];
    int mLot;       // 0x120 Wii +0x13C, the lot under the cursor. Name ours.

    char *GetVariable(const char *name);     // 0x2FAA18
    int GetLocalizable(const char *name);    // 0x2F40A8
    void MakeTravelTimeMsg(BString2 &text);  // 0x2F5210
    int IsValidLot(int lot);                 // 0x2FADF0
    void ResetCursor();                  // 0x2FAAB8
    void SetCursor(u32 x, u32 y);        // 0x2FAB18
    const u16 *GetLotName(int lot);
};

#endif
