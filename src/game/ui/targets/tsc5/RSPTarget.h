#ifndef GAME_UI_TARGETS_TSC5_RSPTARGET_H
#define GAME_UI_TARGETS_TSC5_RSPTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/statemachine/UIObjectBase.h"

// One entry of RSPTarget's list, 0x20 bytes, ending in two strings. Names ours.
struct RSPEntry {
    u32 field_0x0[3];
    int field_0xc;       // 0xc  printed as RSP_rel<n>
    u32 field_0x10[2];
    BString2 field_0x18; // 0x18
    BString2 field_0x1c; // 0x1c
};

// Wii: RSPTarget, the relationship side panel. PS2 vtable 0x4D34A0: the destructor (0x2D5130)
// stores it; SetVariable and Draw are UIObjectBase's. The fields are only the ones the
// functions decompiled so far touch. Wii offsets are 0x1C more (+0x10 more from +0xB8 on).
class RSPTarget : public UIObjectBase {
public:
    int mExists;  // 0x88  Wii +0xA4, a byte; set when the movie asks RSP_exists. Name ours.
    u32 pad_0x8c[4];
    RSPEntry *mEntries; // 0x9c  an array from new[]; the destructor frees it
    u32 pad_0xa0;
    int mNumEntries;    // 0xa4  Wii +0xB4
    u32 pad_0xa8[4];
    int mHilite;  // 0xb8  Wii +0xC8, the highlighted entry. Name ours.

    virtual ~RSPTarget(); // 0x2D5130
    virtual int GetVariable(const char *name);    // 0x2E6EE0, a char *
    virtual int GetLocalizable(const char *name); // 0x2D52F0, a u16 *
    virtual void Update();                        // 0x2D54B8
};

#endif
