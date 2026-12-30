#ifndef GAME_UI_TARGETS_TSC6_CLPTARGET_H
#define GAME_UI_TARGETS_TSC6_CLPTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: CLPTarget, the clothing picker (its movie's variables are BBS_). PS2 vtable 0x4D6340:
// the destructor stores it; Draw is UIObjectBase's. The fields are only the ones the functions
// decompiled so far touch.
// One entry of CLPTarget::CLPIconDataTable, 16 bytes. The first word looks like a shader hash
// and the names are PDA string names (header_hats first). The struct name and the field names
// are ours.
struct CLPIconData {
    u32 mIcon;               // 0x0
    const char *mTitle;      // 0x4  the section's title string
    const char *mSubtitle;   // 0x8
    u32 field_0xc;           // 0xc
};

class CLPTarget : public UIObjectBase {
public:
    u32 mFilter;    // 0x88  a button filter id; the destructor pops it. Name ours.
    int mSelection; // 0x8c  Wii +0xA8, the entry the grid starts on. Name ours.
    UIObjectBase *mChild; // 0x90  Wii +0xAC, deleted when the picker closes. Name ours.
    int mClosing;   // 0x94  Wii +0xB0, how the picker closed; 1 accepts. Name ours.

    static int CLPLastIndex; // 0x499D78, Wii's name: the entry last picked or highlighted
    static const CLPIconData CLPIconDataTable[]; // 0x4D4718

    static bool FlashScreenReady(); // 0x2F9608
    CLPTarget();          // 0x2EB368
    virtual ~CLPTarget(); // 0x2EBB08
    virtual void SetVariable(const char *name, const char *value); // 0x2EBC78
    virtual int GetVariable(const char *name);    // 0x2EBEC8, a char *
    virtual int GetLocalizable(const char *name); // 0x2EC018
    virtual void Update();                        // 0x2F9570
};

#endif
