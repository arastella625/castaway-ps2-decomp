#ifndef GAME_UI_CORE_UIQDTARGET_H
#define GAME_UI_CORE_UIQDTARGET_H

#include "common/types.h"

// Wii: UIQDTarget, the UI target that reads quickdata text. Only what callers use is declared.
class UIQDTarget {
public:
    // Flash asks for "<x>:<table>:<y>:<row>" and gets the row's text as UTF-8. Tables:
    // NewUIStrings, PDAStrings and HouseData. Probably the UIObjectBase virtual; its vtable
    // is not found yet.
    int GetVariable(const char *name); // 0x274FE0, a char *

    // Replaces the quickdata tokens in a string in place. The return type is a guess.
    static void UIQDSubstitutionStrings(u16 *text); // 0x2753B8
};

#endif
