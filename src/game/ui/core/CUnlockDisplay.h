#ifndef GAME_UI_CORE_CUNLOCKDISPLAY_H
#define GAME_UI_CORE_CUNLOCKDISPLAY_H

#pragma interface

#include "common/types.h"

// Wii: CUnlockDisplay, one 3D model in the UI (UI3D owns them). Only what UI3D uses; the vptr's
// place is from its deletes.
class CUnlockDisplay {
public:
    u8 pad_0x0[0x4e8];
    // vptr 0x4e8

    virtual ~CUnlockDisplay();
    void Update(); // 0x33D0E0
};

#endif
