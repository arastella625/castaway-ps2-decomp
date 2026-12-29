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
    // Wii: GOLTarget::TabPage, one page of a tab; its constructor sets the first four words to
    // -1 and clears the byte at +0x10, a word here.
    struct TabPage {
        int mGoalState[4]; // 0x0  per goal: 0 and 1 pick UpdateGoalShaders' two looks, else none
        int mHasGoals; // 0x10  SetVariable's page change skips pages without it. Name ours.

        TabPage() : mHasGoals(0)
        {
            for (int i = 0; i < 4; i++)
                mGoalState[i] = -1;
        }
    };

    // Wii: GOLTarget::BookTab, one tab of goals; its constructor builds three TabPages at +0xC.
    struct BookTab {
        u32 mShader;         // 0x0  ChangeTab installs it on a tab it leaves, if unlocked
        u32 mSelectedShader; // 0x4  installed on the tab ChangeTab opens
        u32 mLockedShader;   // 0x8  installed on a locked tab it leaves
        TabPage mPages[3]; // 0xc
        int mCurrentPage; // 0x48
        int mPageCount;   // 0x4c
        int mUnlocked;    // 0x50  Wii a byte

        BookTab()
        {
            mSelectedShader = mShader = mLockedShader = 0x9F93FF74;
            mPageCount = 0;
            mCurrentPage = 0;
            mUnlocked = 0;
        }
    };

    UIStringGenerator field_0x88; // 0x88  Wii 0xA4
    UIStringGenerator field_0x90; // 0x90  Wii 0xAC
    UIStringGenerator field_0x98; // 0x98  Wii 0xB4
    int mTab;                     // 0xa0  Wii 0xBC, the open tab. Name ours.
    BookTab *mTabs[6];            // 0xa4  Wii 0xC0
    u32 mFilter;                  // 0xbc  a button filter id the destructor pops

    GOLTarget();                                                   // 0x2ECF70
    virtual ~GOLTarget();                                          // 0x2ED948
    virtual void SetVariable(const char *name, const char *value); // 0x2F9B88
    virtual int GetVariable(const char *name);                     // 0x2EDAC8, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2EDC78, a u16 *

    void ChangeTab(int tab);    // 0x2EDEA8
    void UpdateGoalShaders();   // 0x2EE000
};

#endif
