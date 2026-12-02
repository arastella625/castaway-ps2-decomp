#ifndef ENGINE_MANAGER_ECONTROLLERMANAGER_H
#define ENGINE_MANAGER_ECONTROLLERMANAGER_H

#include "common/types.h"

class EController;

// Wii: EControllerManager. Only what the decompiled functions use is declared.
class EControllerManager {
public:
    u32 field_0x0; // 0x00

    // Wii: one per pad; PS2 has two (Wii four).
    static EController *_ctrlPads[2]; // 0x50A758

    u32 GetPlayerControllerIndex();
    EController *GetController(int index);
    EController *GetPlayerController(); // 0x4111C0
};

// Wii: _pCtrlMan, the one manager.
extern EControllerManager *_pCtrlMan; // 0x4A0680

#endif
