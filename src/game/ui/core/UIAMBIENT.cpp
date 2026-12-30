#include "game/ui/core/UIAMBIENT.h"
#include "game/ui/core/OptionsRecon.h"
#include "game/simulator/core/cGZSnd.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/core/EAudio.h"
#include "engine/manager/EAudioSampleManager.h"
#include "game/level/EResourceManager.h"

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

// A random sound, not the last one if two more tries help, every 5 to 10 seconds. It goes
// quiet when no screen has asked for ambient sounds for four updates.
void UIAMBIENT::Update()
{
    for (int i = 0; i < 3; i++)
        UpdateAmbientAudioLoad(i);
    if (field_0x60) {
        field_0x60--;
        if (field_0x60 == 0)
            field_0x4c = 0;
    }
    if (field_0x4c && field_0x50 > 0.0f) {
        field_0x50 -= _dt;
        if (field_0x50 <= 0.0f) {
            int tries = 3;
            u32 sound;
            do {
                sound = (field_0x64 + (rand() >> 2)) % (u32)mSoundCount;
                tries--;
            } while (sound == field_0x64 && tries);
            field_0x64 = sound;
            PlaySound(mSounds[sound]);
            field_0x50 = 5.0f;
            field_0x50 += (rand() >> 2) % 500 * 0.01f;
        }
    }
}

// UIAUDIO::UpdateAudioLoad with one side, picked at random, up to a quarter as loud or louder.
void UIAMBIENT::UpdateAmbientAudioLoad(int voice)
{
    if (mSampleIds[voice] == 0 || mSamples[voice] != 0)
        return;
    mSamples[voice] = _pAudiosampleman->GetRef(mSampleIds[voice]);
    if (mSamples[voice] == 0 || mPlaying[voice] != 0)
        return;
    field_0x28[voice] = 1.0f;
    field_0x34[voice] = 1.0f;
    field_0x28[voice] = field_0x28[voice] * 0.1f * _globals.mOptionsRecon->GetSFXVolume();
    field_0x34[voice] = field_0x34[voice] * 0.1f * _globals.mOptionsRecon->GetSFXVolume();
    int random = rand() >> 2;
    f32 scale = random % 751 * 0.001f;
    scale += 0.25f;
    if (random & 1)
        field_0x34[voice] *= scale;
    else
        field_0x28[voice] *= scale;
    _pActualAudio->AudioBindVoice(mVoices[voice], mSampleIds[voice]);
    mPlaying[voice] = 1;
    EVoiceDesc desc;
    desc.SetPlaying(true);
    desc.SetLeftVolume(field_0x28[voice]);
    desc.SetRightVolume(field_0x34[voice]);
    desc.SetPitch(1.0f);
    _pActualAudio->SetVoiceState(mVoices[voice], desc);
}
