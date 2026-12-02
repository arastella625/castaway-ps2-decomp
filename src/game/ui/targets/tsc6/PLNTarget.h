#ifndef GAME_UI_TARGETS_TSC6_PLNTARGET_H
#define GAME_UI_TARGETS_TSC6_PLNTARGET_H

#include "common/types.h"

// One entry of PLNTarget::PLNIconDataTable, 0x18 bytes. As in CLPTarget's table, the first
// word looks like a shader hash and the second is a PDA string name. Names ours.
struct PLNIconData {
    u32 mIcon;           // 0x00
    const char *mTitle;  // 0x04
    u32 field_0x8[4];    // 0x08
};

// Wii: PLNTarget, the plans picker (its movie's variables are BBS_, as in CLPTarget). Only the
// functions decompiled so far are declared, as plain member functions; the fields are only the
// ones they touch.
class PLNTarget {
public:
    u32 pad_0x0[0x23];
    int mSelection; // 0x8c  Wii +0xA8. Name ours.

    static PLNIconData PLNIconDataTable[]; // 0x4D5CC8

    int GetLocalizable(const char *name); // 0x2F7238
};

#endif
