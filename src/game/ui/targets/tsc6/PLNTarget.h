#ifndef GAME_UI_TARGETS_TSC6_PLNTARGET_H
#define GAME_UI_TARGETS_TSC6_PLNTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// One entry of PLNTarget::PLNIconDataTable, 0x18 bytes. As in CLPTarget's table, the first
// word looks like a shader hash and the second is a PDA string name. Names ours.
struct PLNIconData {
    u32 mIcon;           // 0x00
    const char *mTitle;  // 0x04
    const char *mIconName;     // 0x08  the movie's name for the picture. Name ours.
    const char *mVariableName; // 0x0c  and for a value it reads. Name ours.
    int field_0x10;      // 0x10
    int mMode;           // 0x14  the crafting screen's mode for it (KFTTarget::GetLocalizable)
};

// Wii: PLNTarget, the plans picker (its movie's variables are BBS_, as in CLPTarget). PS2
// vtable 0x4D6380: the destructor stores it; Draw is UIObjectBase's. The fields are only the
// ones the functions decompiled so far touch.
class PLNTarget : public UIObjectBase {
public:
    u32 mFilter;    // 0x88  a button filter id; the destructor pops it. Name ours.
    int mSelection; // 0x8c  Wii +0xA8. Name ours.
    UIObjectBase *mChild; // 0x90  deleted when the picker closes, as in CLPTarget. Name ours.
    int mClosing;   // 0x94  how the picker closed; 1 accepts. Name ours.

    static int PLNLastIndex; // 0x49A6E0, Wii's name: the entry last picked or highlighted
    static int m_object; // 0x49A6E4, Wii's name: the station AutolaunchCrafting was asked about
    static const PLNIconData PLNIconDataTable[]; // 0x4D5CC8

    static bool FlashScreenReady(); // 0x2FB8E0
    PLNTarget();          // 0x2F6308
    virtual ~PLNTarget(); // 0x2F6B08
    virtual void SetVariable(const char *name, const char *value); // 0x2F6C78
    virtual int GetVariable(const char *name);    // 0x2F6FA8, a char *
    virtual int GetLocalizable(const char *name); // 0x2F7238
    virtual void Update();                        // 0x2FB838
};

#endif
