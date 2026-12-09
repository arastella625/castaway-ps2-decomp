#ifndef GAME_UI_TARGETS_S2C_PCTTARGET_H
#define GAME_UI_TARGETS_S2C_PCTTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

#include "game/ui/targets/tsc5/UISimulatorSupport.h"

class BBHTarget;
class EController;

// Wii: PCTTarget, the build/buy controller in s2c. PS2 vtable 0x4CE188: UIObjectBase's slots
// with Draw inherited, then the two dialog callbacks. Fields are mapped from the Wii's offsets
// as the functions below use them; the gaps are not read yet. Names ours.
class PCTTarget : public UIObjectBase {
public:
    u8 pad_0x88[0x10];
    u32 mFilter;         // 0x98  Wii 0xB4, the controller filter Update reads the button with
    u32 pad_0x9c;
    bool field_0xa0;     // 0xa0  Wii 0xBC, set by exit_build_buy
    u8 pad_0xa4[0x54];
    bool field_0xf8;     // 0xf8  Wii 0x10D: exit_build_buy closes the dialog instead of leaving
    u32 field_0xfc;      // 0xfc  cleared by both dialog callbacks
    u8 pad_0x100[0x140];
    BBHTarget *mBBH;     // 0x240  Wii 0x264, the build/buy HUD
    u8 pad_0x244[0x10];
    UISimulatorSupport::FireMarshall mFireMarshall; // 0x254  Wii 0x278
    u8 pad_0x258[0xac];
    EController *mController; // 0x304  Wii 0x320
    u8 pad_0x308[0x30];
    u32 mBBSFilter;      // 0x338  Wii 0x350, the "BBS" button filter launch_bbs pushes
    u32 pad_0x33c;
    bool field_0x340;    // 0x340  Wii 0x355, set_dialog_visible's third argument

    virtual ~PCTTarget();                                          // 0x2AF9E8
    virtual void SetVariable(const char *name, const char *value); // 0x2AFDB0
    virtual int GetVariable(const char *name);                     // 0x2B0400, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2B0990, a u16 *
    virtual void Update();                                         // 0x2B1018
    virtual void ZeroInputCallback();                              // 0x2C0140
    virtual void DialogClosedCallback();                           // 0x2C0148

    // Wii: set_dialog_visible(bool, bool, bool), inline on PS2 where its callers pass
    // constants. The show branch is not needed yet.
    bool set_dialog_visible_hidden(bool keep)
    {
        field_0x340 = keep;
        AptViewer_CallFunction("catHide", 0, 0, 0, 0);
        return true;
    }

    bool exit_build_buy(); // 0x2C0150
    // Wii: what the build/buy interactor is doing; Update leaves the button alone in states
    // 2, 4, 6 and 8.
    int get_interactor_state() const; // 0x2B4B90
    bool launch_bbs();     // 0x2C01F0
    bool FlashScreenReady(); // 0x2C0290
};

#endif
