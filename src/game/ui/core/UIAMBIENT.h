#ifndef GAME_UI_CORE_UIAMBIENT_H
#define GAME_UI_CORE_UIAMBIENT_H

#include "common/types.h"

// Wii: UIAMBIENT, the front end's ambient sound player, a singleton made on first use. The
// PS2 addresses come from KBXTarget::Update, whose Wii body is Instance() then
// UpdateAmbientSounds(); the PS2 body inlines Instance() and allocates 0x6C bytes. Wii gives
// it a vtable (a virtual destructor); where its vptr sits on PS2 is not known, so the size is
// one pad.
class UIAMBIENT {
public:
    u8 pad_0x0[0x6c];

    UIAMBIENT();                // 0x273158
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
