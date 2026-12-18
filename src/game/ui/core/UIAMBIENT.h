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
    int mCurrent;        // 0x00  the voice the next sound takes
    EVoice *mVoices[3];  // 0x04
    void *mSamples[3];   // 0x10  the loaded sample each voice plays, as in UIAUDIO
    u32 mSampleIds[3];   // 0x1c
    f32 field_0x28[3];   // 0x28
    f32 field_0x34[3];   // 0x34
    int mPlaying[3];     // 0x40  Wii bytes
    int field_0x4c;      // 0x4c  Wii a byte: sounds play while it is set
    f32 field_0x50;      // 0x50  seconds to the next sound (Update)
    int mScreen;         // 0x54  starts at 2, the one with no sounds
    const u32 *mSounds;  // 0x58  the screen's table of sound ids
    int mSoundCount;     // 0x5c
    int field_0x60;      // 0x60  UpdateAmbientSounds sets 4; Update counts it down to quiet
    u32 field_0x64;      // 0x64  the last sound's place in mSounds
    // vptr                 0x68

    UIAMBIENT();                // 0x273158
    virtual ~UIAMBIENT();       // 0x27AAA8
    // Wii: eUIAMBIENT_screen. 0 is the front end and 1 Create A Sim; names ours.
    enum eUIAMBIENT_screen { UIAMBIENT_FRONTEND = 0, UIAMBIENT_CAS = 1, UIAMBIENT_NONE = 2 };
    void InitAmbientSounds(eUIAMBIENT_screen screen); // 0x27AC20
    void PlaySound(u32 sound);                        // 0x273210
    void StopSound(int voice);                        // 0x27AB68
    void UpdateAmbientAudioLoad(int voice);           // 0x273458
    void UpdateAmbientSounds(); // 0x27ACD0
    void Update();              // 0x273308

    static u32 UIAMBIENT_frontend[];    // 0x4BFA20, Wii's names
    static u32 UIAMBIENT_cas[];         // 0x4BFAE0
    static int AMBIENT_Store_lengths[]; // 0x492920: 47 and 24

    static UIAMBIENT *s_pInstance; // 0x492928
    static UIAMBIENT *Instance()
    {
        if (!s_pInstance)
            s_pInstance = new UIAMBIENT;
        return s_pInstance;
    }
};

#endif
