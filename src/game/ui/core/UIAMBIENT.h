#ifndef GAME_UI_CORE_UIAMBIENT_H
#define GAME_UI_CORE_UIAMBIENT_H

#pragma interface

#include "common/types.h"

class EVoice;

// Wii: UIAMBIENT, the front end's ambient sound player, a singleton made on first use. The
// PS2 addresses come from KBXTarget::Update, whose Wii body is Instance() then
// UpdateAmbientSounds(); the PS2 body inlines Instance() and allocates 0x6C bytes. PS2 vtable 0x4C53F0. Names ours.
class UIAMBIENT {
public:
    u32 field_0x0;       // 0x00
    EVoice *mVoices[3];  // 0x04
    u32 field_0x10[3];   // 0x10
    u32 field_0x1c[3];   // 0x1c
    f32 field_0x28[3];   // 0x28
    f32 field_0x34[3];   // 0x34
    int field_0x40[3];   // 0x40  Wii bytes
    int field_0x4c;      // 0x4c  Wii a byte
    f32 field_0x50;      // 0x50
    int field_0x54;      // 0x54  starts at 2
    int field_0x58;      // 0x58
    int field_0x5c;      // 0x5c
    int field_0x60;      // 0x60  UpdateAmbientSounds sets 4
    int field_0x64;      // 0x64
    // vptr                 0x68

    UIAMBIENT();                // 0x273158
    virtual ~UIAMBIENT();       // 0x27AAA8
    void UpdateAmbientSounds(); // 0x27ACD0

    static UIAMBIENT *s_pInstance; // 0x492928
    static UIAMBIENT *Instance()
    {
        if (!s_pInstance)
            s_pInstance = new UIAMBIENT;
        return s_pInstance;
    }
};

#endif
