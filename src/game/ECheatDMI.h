#ifndef GAME_ECHEATDMI_H
#define GAME_ECHEATDMI_H

#pragma interface

#include "engine/utility/EDebugMenuItem.h"
#include "game/ECheats.h"

// Wii: ECheatDMI, the debug menu's line for one cheat. PS2 vtable 0x4DB060.
class ECheatDMI : public EDebugMenuItem {
public:
    ECheatLookup *mLookup; // 0xc

    virtual void GetDescription(char *out, int size);              // 0x346908
    virtual void GetValue(char *out);                              // 0x314968
    virtual void ButtonPress(EDebugMenuButton button);             // 0x314A88
    virtual void ButtonPress(EDebugMenuButton button, f32 amount); // 0x314C78
    virtual int GetType();                                         // 0x346950
    virtual void *GetVariable();                                   // 0x346960
};

#endif
