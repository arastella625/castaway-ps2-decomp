#ifndef GAME_UI_TARGETS_S2C_INGTARGET_H
#define GAME_UI_TARGETS_S2C_INGTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialog.h"
#include "game/ui/targets/tsc5/UIStringGenerator.h"

// Wii: INGTarget, the ingredient (cooking) screen in s2c. PS2 vtable 0x4CE230: Draw is
// UIObjectBase's. A HelpDialogCallback is its second base, whose vptr the destructor stores at
// 0x88 (0x4CE218). The fields are Wii's less 0x24 (Wii keeps the second vptr at 0xA4), with
// the byte flags as 4-byte bools. Names ours.
class INGTarget : public UIObjectBase, public HelpDialogCallback {
public:
    UIStringGenerator field_0x8c; // 0x8c  Wii 0xB0
    UIStringGenerator field_0x94; // 0x94
    UIStringGenerator field_0x9c; // 0x9c
    UIStringGenerator field_0xa4; // 0xa4  Wii 0xC8
    u32 pad_0xac[2];
    u32 mFilter;              // 0xb4  Wii 0xD0, the button filter the destructor pops
    HelpDialog mHelpDialog;   // 0xb8  Wii 0xD4
    u8 pad_0x158[0x1b74];
    f32 mDialogTimer;   // 0x1ccc  Wii 0x1CF0: counts down, then the dialog ends
    bool mDialogEnded;  // 0x1cd0  Wii 0x1CF4
    u32 pad_0x1cd4;
    bool mLoadScreens;  // 0x1cd8  Wii 0x1CFC: Update loads screens 0x47 and 0x4D once

    virtual ~INGTarget();                                          // 0x2A23A0
    virtual void SetVariable(const char *name, const char *value); // 0x2A2580
    virtual int GetVariable(const char *name);                     // 0x2A2AC0, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2A2F38, a u16 *
    virtual void Update();                                         // 0x2BC448

    virtual void onHelpDialogSelection(int selection); // 0x2BC738

    void EndDialog(bool a); // 0x2A3898

    // Wii: SetRefrigeratorLevel, a static setter the destructor calls with 0; PS2 inlines it.
    static int s_RefrigeratorLevel; // 0x4997F8, name ours
    static void SetRefrigeratorLevel(int level) { s_RefrigeratorLevel = level; }
};

#endif
