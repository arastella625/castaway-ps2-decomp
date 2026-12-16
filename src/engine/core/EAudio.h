#ifndef ENGINE_CORE_EAUDIO_H
#define ENGINE_CORE_EAUDIO_H

#include "common/types.h"

class EMsgQueue;
class EVoice;

// Wii: EPMDesc, what PlayMusic plays (cGZMusic::Play). Our names but the class's.
struct EPMDesc {
    u32 mStreamID; // 0x00
    int field_0x4; // 0x04  0
    int field_0x8; // 0x08  -1
    bool mLoop;    // 0x0c  the constructor's bool; Wii: a byte
    bool field_0x10; // 0x10  false; Wii: a byte at 0xd

    EPMDesc(u32 streamID, bool loop); // 0x4315A8
    EPMDesc(const char *name, bool loop); // 0x4315C8  by the stream's name
};
struct EVoiceDesc;

// Wii: EAudio, the audio interface (ENgcAudio there). Slots in the Wii's order up to the one
// the decompiled code calls; TheSimsEAMovieState::Startup's call lands on slot 13 on both
// builds. EA_EVENT is an enum on Wii, an int here.
class EAudio {
public:
    virtual ~EAudio();
    virtual void InitAudio() = 0;
    virtual void Shutdown() = 0;
    virtual void Update() = 0;
    virtual void Flush(bool a) = 0;
    virtual void AddEvent(int event, EMsgQueue &queue, u32 a) = 0;
    virtual void RemoveEvent(int event, EMsgQueue &queue, u32 a) = 0;
    virtual void PlayMusic(const EPMDesc &desc) = 0;
    virtual void StopMusic() = 0;
    virtual void PauseMusic() = 0;
    virtual void PauseFX() = 0;
    virtual void ResumeFX() = 0;
    virtual void ResumeMusic() = 0;
    virtual void SetMusicVolume(f32 volume) = 0;
    virtual f32 GetMusicVolume() = 0;
    virtual void SetMusicPan(f32 pan) = 0;
    virtual f32 GetMusicPan() = 0;
    virtual bool IsPlayingMusic() = 0;
    virtual EVoice *AudioAllocVoice() = 0;
    virtual void FreeVoice(EVoice *voice) = 0;
    virtual void AudioBindVoice(EVoice *voice, u32 sample) = 0;
    virtual void UnbindVoice(EVoice *voice) = 0;
    virtual void GetVoiceState(EVoice *voice, EVoiceDesc &desc) = 0;       // PS2 +0xB8 (cGZSnd::IsPlaying)
    virtual void SetVoiceState(EVoice *voice, const EVoiceDesc &desc) = 0; // PS2 +0xC0 (cGZSnd::Stop)

    // Wii: AdjustMusicVolume, inlined on PS2 (TheSimsSimsIntroMovieState::Update). True once
    // the volume is at either end.
    bool AdjustMusicVolume(f32 change)
    {
        bool atEnd = false;
        f32 volume = GetMusicVolume() + change;
        if (volume > 1.0f) {
            volume = 1.0f;
            atEnd = true;
        } else if (volume < 0.0f) {
            volume = 0.0f;
            atEnd = true;
        }
        SetMusicVolume(volume);
        return atEnd;
    }
};

// Wii: _pActualAudio, the one audio object.
extern EAudio *_pActualAudio; // 0x4A0670

#endif
