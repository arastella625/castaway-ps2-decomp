#ifndef GAME_CAS_CASTWEAKTOOL_H
#define GAME_CAS_CASTWEAKTOOL_H

#pragma interface

#include "common/EVec3.h"
#include "common/types.h"

// Wii: CasTweakTool, a developers' tool to move the Create-a-Sim camera. The release build never
// turns it on; the scene still tells it where the camera is. PS2 vtable 0x4AB5A0.
class CasTweakTool {
public:
    EVec3 mPosition;       // 0x00
    EVec3 mTarget;         // 0x0c
    u8 pad_0x18[0x14];     // 0x18
    int field_0x2c;        // 0x2c
    u8 pad_0x30[0x8];      // 0x30
    // vtable pointer         0x38

    virtual ~CasTweakTool(); // 0x145518
    void GetCamera(EVec3 &position, EVec3 &target) const;       // 0x145548  Wii's name
    void SetCamera(const EVec3 &position, const EVec3 &target); // 0x145580
};

extern CasTweakTool _gCasTweakTool; // 0x50A9F0  Wii's name

#endif
