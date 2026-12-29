#ifndef GAME_UI_TARGETS_TSC5_PERTARGET_H
#define GAME_UI_TARGETS_TSC5_PERTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: PERTarget, the personal screen, whose tabs are separate targets. Field names ours.
class PERTarget : public UIObjectBase {
public:
    int mLoaded;          // 0x88  the movie has asked for PER_exists
    u32 pad_0x8c;
    UIObjectBase *mTabTargets[3]; // 0x90  set_tab shows and hides them

    PERTarget(); // 0x2D0718
    virtual ~PERTarget();
    virtual void SetVariable(const char *name, const char *value); // 0x2E5620
    virtual int GetVariable(const char *name);    // 0x2E56C0, a char *
    virtual int GetLocalizable(const char *name); // 0x2E5768, a u16 *
    virtual void Update();                        // 0x2E5618, empty
    static bool FlashScreenReady();                      // 0x2E57E8
    void set_tab(int tab);                        // 0x2D0F38, name ours
};

#endif
