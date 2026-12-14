#ifndef GAME_UI_TARGETS_S2C_R2LTARGET_H
#define GAME_UI_TARGETS_S2C_R2LTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: R2LTarget, a UI target (its strings say "R2L"). PS2 vtable 0x4CE0F0: the destructor
// (0x2B6A40) stores it at +0x84, Draw is UIObjectBase's. Only the field GetVariable reads is
// known: Wii 0xB0, PS2 0x94.
class R2LTarget : public UIObjectBase {
public:
    u8 pad_0x88[0xc];  // 0x88
    int mTotalInventory; // 0x94  what Flash reads as "R2L_TotInv". Name ours.

    virtual ~R2LTarget();                                          // 0x2B6A40
    virtual void SetVariable(const char *name, const char *value); // 0x2B6C70
    virtual int GetVariable(const char *name);                     // 0x2C0AF0, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2B6F40
    virtual void Update();                                         // 0x2C0B98, empty
};

#endif
