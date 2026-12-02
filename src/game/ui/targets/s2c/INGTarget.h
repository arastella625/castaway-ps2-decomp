#ifndef GAME_UI_TARGETS_S2C_INGTARGET_H
#define GAME_UI_TARGETS_S2C_INGTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: INGTarget, the ingredient (cooking) screen in s2c. PS2 vtable 0x4CE230: Draw is
// UIObjectBase's. Only the fields Update reads are laid out; they are Wii's less 0x24, with
// the byte flags as 4-byte bools. Names ours.
class INGTarget : public UIObjectBase {
public:
    u8 pad_0x88[0x1c44];
    f32 mDialogTimer;   // 0x1ccc  Wii 0x1CF0: counts down, then the dialog ends
    bool mDialogEnded;  // 0x1cd0  Wii 0x1CF4
    u32 pad_0x1cd4;
    bool mLoadScreens;  // 0x1cd8  Wii 0x1CFC: Update loads screens 0x47 and 0x4D once

    virtual ~INGTarget();                                          // 0x2A23A0
    virtual void SetVariable(const char *name, const char *value); // 0x2A2580
    virtual int GetVariable(const char *name);                     // 0x2A2AC0, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2A2F38, a u16 *
    virtual void Update();                                         // 0x2BC448

    void EndDialog(bool a); // 0x2A3898
};

#endif
