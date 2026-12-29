#ifndef GAME_UI_CORE_UIANALOG_H
#define GAME_UI_CORE_UIANALOG_H

#pragma interface

#include "game/statemachine/UIObjectBase.h"

// Wii: UIAnalog, which lets a movie read the two sticks.
class UIAnalog : public UIObjectBase {
public:
    UIAnalog(); // 0x277F28
    virtual ~UIAnalog();                       // 0x27FA78
    virtual int GetVariable(const char *name); // 0x2783D8, a char *
};

#endif
