#include "game/ui/core/UIAMBIENT.h"
#include "common/EGlobal.h"
#include "engine/core/EAudio.h"
#include "game/level/EResourceManager.h"

// Wii: _pAudiosampleman, the resource manager for sound samples.
extern EResourceManager *_pAudiosampleman; // 0x596FF0

UIAMBIENT::UIAMBIENT()
{
    mCurrent = 0;
    field_0x4c = 0;
    field_0x50 = 0;
    mScreen = 2;
    mSounds = 0;
    mSoundCount = 0;
    field_0x60 = 0;
    field_0x64 = 0;
    for (int i = 0; i < 3; i++) {
        mVoices[i] = 0;
        mVoices[i] = _pActualAudio->AudioAllocVoice();
        mSamples[i] = 0;
        mSampleIds[i] = 0;
        field_0x28[i] = 0;
        field_0x34[i] = 0;
        mPlaying[i] = 0;
    }
}

// All that is left of it: the Wii's is as short.
void UIAMBIENT::UpdateAmbientSounds()
{
    field_0x60 = 4;
}

UIAMBIENT::~UIAMBIENT()
{
    for (int i = 0; i < 3; i++) {
        if (mVoices[i]) {
            StopSound(i);
            _pActualAudio->FreeVoice(mVoices[i]);
            mVoices[i] = 0;
        }
    }
}

void UIAMBIENT::StopSound(int voice)
{
    if (_globals.mEnableSound && mVoices[voice] && mSampleIds[voice]) {
        _pAudiosampleman->DelRefAsync(mSampleIds[voice], 1);
        mSampleIds[voice] = 0;
        mSamples[voice] = 0;
        if (mPlaying[voice]) {
            _pActualAudio->UnbindVoice(mVoices[voice]);
            mPlaying[voice] = 0;
        }
    }
}

// Takes the three voices in turn, as UIAUDIO does its five.
void UIAMBIENT::PlaySound(u32 sound)
{
    if (_globals.mEnableSound && mVoices[mCurrent]) {
        if (mSampleIds[mCurrent]) {
            _pAudiosampleman->DelRefAsync(mSampleIds[mCurrent], 1);
            mSamples[mCurrent] = 0;
        }
        mSampleIds[mCurrent] = sound;
        _pAudiosampleman->AddRefAsync(mSampleIds[mCurrent]);
        UpdateAmbientAudioLoad(mCurrent);
        mCurrent = mCurrent + 1 > 2 ? 0 : mCurrent + 1;
        StopSound(mCurrent);
    }
}

void UIAMBIENT::InitAmbientSounds(eUIAMBIENT_screen screen)
{
    mScreen = screen;
    if (mScreen > 2)
        mScreen = 2;
    field_0x4c = 1;
    field_0x50 = 0.5f;
    field_0x60 = 4;
    mSoundCount = AMBIENT_Store_lengths[mScreen];
    switch (mScreen) {
    case 0:
        mSounds = UIAMBIENT_frontend;
        break;
    case 1:
        mSounds = UIAMBIENT_cas;
        break;
    case 2:
        field_0x4c = 0;
        mSounds = 0;
        mSoundCount = 0;
        field_0x60 = 0;
        break;
    }
}
