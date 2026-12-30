#ifndef GAME_UI_TARGETS_TSC5_PERTARGET_H
#define GAME_UI_TARGETS_TSC5_PERTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: PERTarget, the personal screen, whose tabs are separate targets. Field names ours.
class PERTarget : public UIObjectBase {
public:
    int mLoaded;          // 0x88  the movie has asked for PER_exists
    u32 mFilter;          // 0x8c  the button filter the destructor pops
    class R2LTarget *mRelationships; // 0x90  tab 1
    class CSPTarget *mSimInfo;       // 0x94  tabs 2, 3 and 5, which are its own tabs 0 to 2
    class PRGTarget *mProgress;      // 0x98  tab 6

    PERTarget(); // 0x2D0718
    virtual ~PERTarget(); // 0x2D0C40
    static u32 m_lastTab;    // 0x499C58, Wii's name
    static int m_HelpIndex;    // 0x499C5C, Wii's name: the tutorial SelectTab showed last
    static int m_HelpSubIndex; // 0x499C60, Wii's name: which of its pages is up

    virtual void SetVariable(const char *name, const char *value); // 0x2E5620
    virtual int GetVariable(const char *name);    // 0x2E56C0, a char *
    virtual int GetLocalizable(const char *name); // 0x2E5768, a u16 *
    virtual void Update();                        // 0x2E5618, empty
    static bool FlashScreenReady();                      // 0x2E57E8
    // Wii's names.
    void SelectTab(u32 tab);                      // 0x2D0F38
    static void tutorial_dialog_callback(int selection); // 0x2D0E30
};

#endif
