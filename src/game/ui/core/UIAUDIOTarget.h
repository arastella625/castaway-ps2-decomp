#ifndef GAME_UI_CORE_UIAUDIOTARGET_H
#define GAME_UI_CORE_UIAUDIOTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: UIAUDIOTarget, the UI target Flash plays sounds through ("<x>:<sound>") and asks whether
// a movie is still loading. PS2 vtable 0x4C53B0: the destructor (0x27F508) stores it at +0x84;
// GetLocalizable, Update and Draw are UIObjectBase's. The fields are not laid out yet.
class UIAUDIOTarget : public UIObjectBase {
public:
    UIAUDIOTarget(); // 0x277AD0
    virtual ~UIAUDIOTarget();                                      // 0x27F508
    virtual void SetVariable(const char *name, const char *value); // 0x27F640
    virtual int GetVariable(const char *name);                     // 0x27F798, a char *
};

#endif
