#ifndef GAME_ECHEATDMI_H
#define GAME_ECHEATDMI_H

#pragma interface

#include "engine/utility/EDebugMenuItem.h"
#include "game/ECheats.h"

// Wii: ECheatDMI, a cheat's line in the debug menu. PS2 vtable 0x4DB060.
class ECheatDMI : public EDebugMenuItem {
public:
    ECheatLookup *mCheat; // 0xc  name ours

    ECheatDMI(ECheatLookup *cheat) { mCheat = cheat; }
    virtual void GetDescription(char *out, int size);              // 0x346908
    virtual void GetValue(char *out);                              // 0x314968
    virtual void ButtonPress(EDebugMenuButton button);             // 0x314A88
    virtual void ButtonPress(EDebugMenuButton button, f32 amount); // 0x314C78
    virtual CheatType GetType();                                   // 0x346950
    virtual void *GetVariable();                                   // 0x346960
};
STATIC_ASSERT(ECheatDMI, sizeof(ECheatDMI) == 0x10);

// Wii: CheatMenuParams, the list of the debug menu's lines.
class CheatMenuParams {
public:
    EDebugMenuItem *mHead; // 0x0  names ours
    EDebugMenuItem *mTail; // 0x4
    int mCount;            // 0x8

    void Add(EDebugMenuItem &item);    // 0x3E25E0
    void Remove(EDebugMenuItem &item); // 0x3E2610
    static CheatMenuParams s_cheatMenuParams; // 0x57B030
};

#endif
