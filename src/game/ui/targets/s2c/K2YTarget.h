#ifndef GAME_UI_TARGETS_S2C_K2YTARGET_H
#define GAME_UI_TARGETS_S2C_K2YTARGET_H

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: K2YTarget, the on-screen keyboard in s2c ("K2Y"). It has two vtables on PS2 (its
// destructor, 0x2A53D8, stores 0x4CE438 and 0x4CE4A0), so a second base is not laid out yet
// and only the plain members matched are declared. Names ours.
class K2YTarget : public UIObjectBase {
public:
    u8 pad_0x88[0x4bc];
    bool mWaiting;          // 0x544  Wii 0xBC, cleared when a command goes to the router
    u8 pad_0x548[0x8];
    const char *mCommand;   // 0x550  Wii 0xC0, the router command for accept and cancel

    void InvokeRouterAcceptCommand(); // 0x2EAD98
    void InvokeRouterCancelCommand(); // 0x2EADE0
};

#endif
