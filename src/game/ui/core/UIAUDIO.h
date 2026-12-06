#ifndef GAME_UI_CORE_UIAUDIO_H
#define GAME_UI_CORE_UIAUDIO_H

#include "common/types.h"

// Wii: UIAUDIO, the singleton that plays the UI's sounds by name hash. 0x8C bytes on PS2
// (UIObjectBase::play_error_sound allocates it). Only what callers use is declared.
class UIAUDIO {
public:
    u8 pad_0x0[0x8c];

    UIAUDIO();                  // 0x273678
    void PlaySound(u32 sound);  // 0x2737C8
    // Return types from the Wii's UIObjectBase::InstallAudio, which returns their result.
    int InstallEntry(const char *name, u32 sound, const char *bank); // 0x27ADE8
    int UnInstallEntry(const char *name);                            // 0x27AF60
    void UnInstallAllEntries(const char *bank);                      // 0x27B058

    static UIAUDIO *s_pInstance; // 0x49292C

    // Wii keeps Instance as a function; PS2 inlines it with no null test after the new.
    static UIAUDIO *Instance()
    {
        if (s_pInstance == 0)
            s_pInstance = new UIAUDIO;
        return s_pInstance;
    }
};

#endif
