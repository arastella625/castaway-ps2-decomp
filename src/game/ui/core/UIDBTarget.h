#ifndef GAME_UI_CORE_UIDBTARGET_H
#define GAME_UI_CORE_UIDBTARGET_H

#pragma interface

#include "game/statemachine/UIObjectBase.h"

// Wii: UIDBTarget, which lets a movie read and set the UI database. A name is
// "<x>:<type>:<entry>", the type i, f or s. PS2 vtable 0x4C54A8.
class UIDBTarget : public UIObjectBase {
public:
    UIDBTarget(); // 0x274318
    virtual ~UIDBTarget();                                         // 0x27C170
    virtual void SetVariable(const char *name, const char *value); // 0x274770
    virtual int GetVariable(const char *name);                     // 0x274980, a char *
};

#endif
