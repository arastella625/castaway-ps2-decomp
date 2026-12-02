#ifndef GAME_UI_TARGETS_TSC6_CLPTARGET_H
#define GAME_UI_TARGETS_TSC6_CLPTARGET_H

#include "common/types.h"

// Wii: CLPTarget, the clothing picker (its movie's variables are BBS_). Only the functions
// decompiled so far are declared, as plain member functions; the fields are only the ones
// they touch.
// One entry of CLPTarget::CLPIconDataTable, 16 bytes. The first word looks like a shader hash
// and the names are PDA string names (header_hats first). The struct name and the field names
// are ours.
struct CLPIconData {
    u32 mIcon;               // 0x0
    const char *mTitle;      // 0x4  the section's title string
    const char *mSubtitle;   // 0x8
    u32 field_0xc;           // 0xc
};

class CLPTarget {
public:
    u32 pad_0x0[0x23];
    int mSelection; // 0x8c  Wii +0xA8, the entry the grid starts on. Name ours.

    static CLPIconData CLPIconDataTable[]; // 0x4D4718

    char *GetVariable(const char *name); // 0x2EBEC8
    int GetLocalizable(const char *name); // 0x2EC018
};

#endif
