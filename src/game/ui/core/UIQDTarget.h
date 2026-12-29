#ifndef GAME_UI_CORE_UIQDTARGET_H
#define GAME_UI_CORE_UIQDTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: UIQDTarget, the UI target that reads quickdata text. PS2 vtable 0x4C5528.
class UIQDTarget : public UIObjectBase {
public:
    UIQDTarget(); // 0x274BA8
    virtual ~UIQDTarget(); // 0x27C908
    // Flash asks for "<x>:<table>:<y>:<row>" and gets the row's text as UTF-8. Tables:
    // NewUIStrings, PDAStrings and HouseData.
    virtual int GetVariable(const char *name); // 0x274FE0, a char *

    // The text that "qd:<table>:<column>:<row>" names, or 0.
    static u16 *GetQuickdataText(const char *name); // 0x2751F8

    // Replaces the quickdata tokens in a string in place, and says whether there were any.
    static int UIQDSubstitutionStrings(u16 *text); // 0x2753B8
};

#endif
