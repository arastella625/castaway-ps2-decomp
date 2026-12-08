#ifndef GAME_UI_TARGETS_CAS_CASTARGETTSC6_H
#define GAME_UI_TARGETS_CAS_CASTARGETTSC6_H

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: CASTargetTSC6, the Create-a-Sim main UI target ("cmu" in its Flash calls). Its vtable is
// not found yet, so only the plain members matched are declared. Wii's fields from +0x400 are
// PS2's from +0x3D8. Names ours.
class CASTargetTSC6 : public UIObjectBase {
public:
    u8 pad_0x88[0x350];
    char mScreenName[0xc]; // 0x3d8  Wii 0x400, the first argument of cmuRefresh
    int mScreen;           // 0x3e4  Wii 0x40C, the second, as a number

    void HideFlashUIScreen();    // 0x293E70
    void RefreshCurrentScreen(); // 0x293EA0
};

#endif
