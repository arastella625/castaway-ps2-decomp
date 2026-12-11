#include "game/ui/core/UIAMBIENT.h"
#include "engine/core/EAudio.h"

UIAMBIENT::UIAMBIENT()
{
    field_0x0 = 0;
    field_0x4c = 0;
    field_0x50 = 0;
    field_0x54 = 2;
    field_0x58 = 0;
    field_0x5c = 0;
    field_0x60 = 0;
    field_0x64 = 0;
    for (int i = 0; i < 3; i++) {
        mVoices[i] = 0;
        mVoices[i] = _pActualAudio->AudioAllocVoice();
        field_0x10[i] = 0;
        field_0x1c[i] = 0;
        field_0x28[i] = 0;
        field_0x34[i] = 0;
        field_0x40[i] = 0;
    }
}

// All that is left of it: the Wii's is as short.
void UIAMBIENT::UpdateAmbientSounds()
{
    field_0x60 = 4;
}
