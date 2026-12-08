#ifndef GAME_UI_TARGETS_TSC5_PPCTARGET_H
#define GAME_UI_TARGETS_TSC5_PPCTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"
#include "game/ui/targets/tsc5/NumericalInputSpinner.h"

// Wii: PPCTarget, the pet point converter. PS2 vtable 0x4D3560: the destructor (0x2D1970)
// stores it; Draw is UIObjectBase's. Only the fields the functions decompiled so far touch.
class PPCTarget : public UIObjectBase {
public:
    enum PPCArrowState { };

    UIReflow mReflow; // 0x88  Wii +0xA4
    // Wii bytes at +0xBC to +0xBF. Update shows the menu when field_0xa8 is set and
    // field_0xa4 is not, and hides it the other way round. Names ours.
    bool field_0xa0;  // 0xa0
    bool field_0xa4;  // 0xa4
    bool field_0xa8;  // 0xa8
    bool field_0xac;  // 0xac  while set, Update leaves the menu alone
    u32 pad_0xb0;
    u32 mFilter;      // 0xb4  Wii +0xC4, the button filter the open menu pushes. Name ours.
    int mPetPoints;   // 0xb8  Wii +0xC8; the name is ours
    int field_0xbc;   // 0xbc  Wii +0xCC
    UISimulatorSupport::NumericalInputSpinner mSpinner; // 0xc0  Wii +0xD0

    int SimoleonsToConvert();
    virtual ~PPCTarget();                                          // 0x2D1970
    virtual void SetVariable(const char *name, const char *value);
    virtual int GetVariable(const char *name);    // a char *
    virtual int GetLocalizable(const char *name); // 0x2E5A68, a u16 *
    virtual void Update();
    void ShowPPCMenu_Begin();
    void HidePPCMenu_Begin();
    void UpdateSwfArrowState(PPCArrowState left, PPCArrowState right, bool submit); // 0x2D1CA8
};

#endif
