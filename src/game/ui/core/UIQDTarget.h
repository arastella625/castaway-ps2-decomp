#ifndef GAME_UI_CORE_UIQDTARGET_H
#define GAME_UI_CORE_UIQDTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: UIQDTarget, the UI target that reads quickdata text. PS2 vtable 0x4C5528.
class UIQDTarget : public UIObjectBase {
public:
    virtual ~UIQDTarget(); // 0x27C908
    // Flash asks for "<x>:<table>:<y>:<row>" and gets the row's text as UTF-8. Tables:
    // NewUIStrings, PDAStrings and HouseData.
    virtual int GetVariable(const char *name); // 0x274FE0, a char *

    // Replaces the quickdata tokens in a string in place. The return type is a guess.
    static void UIQDSubstitutionStrings(u16 *text); // 0x2753B8
};

#endif
