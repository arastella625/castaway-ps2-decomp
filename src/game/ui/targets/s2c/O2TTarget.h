#ifndef GAME_UI_TARGETS_S2C_O2TTARGET_H
#define GAME_UI_TARGETS_S2C_O2TTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialog.h"

// Wii: O2TTarget, the options screen in s2c ("O2T"). PS2 vtable 0x4CE1D8: the destructor
// (0x2ACEB0) stores it at +0x84; Update and Draw are UIObjectBase's on PS2 (Wii overrides
// Update). No second base. From the filter on, the fields are Wii's less 0x34 (Wii's
// UIDialog is 0xA0 bytes, PS2's 0x94); PS2 has no WiiMoteToGridInteractor. Names ours.
class O2TTarget : public UIObjectBase {
public:
    u8 pad_0x88[0x20];
    UIDialog field_0xa8;       // 0xa8   Wii 0xC4
    UIDialog field_0x13c;      // 0x13c  Wii 0x164
    u32 mFilter;               // 0x1d0  Wii 0x204, the button filter the destructor pops
    HelpDialog mHelpDialog;    // 0x1d4  Wii 0x208
    u8 pad_0x274[0xc];
    UIObjectBase *field_0x280; // 0x280  Wii 0x2B4, deleted with the screen

    // Wii: m_pSingletonPtr, cleared by the destructor.
    static O2TTarget *m_pSingletonPtr; // 0x499830

    virtual ~O2TTarget();                                          // 0x2ACEB0
    virtual void SetVariable(const char *name, const char *value); // 0x2AD0F8
    virtual int GetVariable(const char *name);                     // 0x2AD6F8, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2ADBF0, a u16 *
};

#endif
