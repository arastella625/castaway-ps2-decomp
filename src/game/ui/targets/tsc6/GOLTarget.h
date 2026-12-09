#ifndef GAME_UI_TARGETS_TSC6_GOLTARGET_H
#define GAME_UI_TARGETS_TSC6_GOLTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/tsc5/UIStringGenerator.h"

// Wii: GOLTarget, the goals screen. PS2 vtable 0x4D62C0: the destructor (0x2ED948) stores it;
// Draw is UIObjectBase's. The fields are Wii's less 0x1C. Names ours.
class GOLTarget : public UIObjectBase {
public:
    // One tab of goals, as GetVariable reads it. Names ours.
    struct GoalTab {
        u32 pad_0x0[0x12];
        int mCurrentPage; // 0x48
        int mPageCount;   // 0x4c
        int mUnlocked;    // 0x50  Wii a byte
    };

    UIStringGenerator field_0x88; // 0x88  Wii 0xA4
    UIStringGenerator field_0x90; // 0x90  Wii 0xAC
    UIStringGenerator field_0x98; // 0x98  Wii 0xB4
    int mTab;                     // 0xa0  Wii 0xBC, the open tab. Name ours.
    GoalTab *mTabs[6];            // 0xa4  Wii 0xC0
    u32 mFilter;                  // 0xbc  a button filter id the destructor pops

    virtual ~GOLTarget();                                          // 0x2ED948
    virtual void SetVariable(const char *name, const char *value); // 0x2F9B88
    virtual int GetVariable(const char *name);                     // 0x2EDAC8, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2EDC78, a u16 *
};

#endif
