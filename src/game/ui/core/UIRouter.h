#ifndef GAME_UI_CORE_UIROUTER_H
#define GAME_UI_CORE_UIROUTER_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UITables.h"

// Wii: UIRouter, the UI object that passes Flash's Get/SetVariable to the command registered
// for the name's prefix ("qd:", "uidb:", "audio:"), or for the whole name. PS2 vtable
// 0x4C54E8: GetLocalizable, Update and Draw are UIObjectBase's.
class UIRouter : public UIObjectBase {
public:
    GetVariableCommandTable *mGetCommands; // 0x88  Wii 0xA4
    SetVariableCommandTable *mSetCommands; // 0x8c  Wii 0xA8

    UIRouter();                                                    // 0x2768C8
    virtual ~UIRouter();                                           // 0x27E848
    virtual void SetVariable(const char *name, const char *value); // 0x27E8B0
    virtual int GetVariable(const char *name);                     // 0x2769B8, a char *
};

#endif
