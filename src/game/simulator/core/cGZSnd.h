#ifndef GAME_SIMULATOR_CORE_CGZSND_H
#define GAME_SIMULATOR_CORE_CGZSND_H

// The vtables stay external symbols, so the rebuild links the game's copies.
#pragma interface

#include "common/types.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/core/EAudio.h"
#include "engine/manager/EAudioSampleManager.h"


// Wii: EVoiceDesc, what EAudio::GetVoiceState fills in and SetVoiceState applies. The flags say
// which fields to apply: 1 and 2 the two volumes, 4 the pitch, 8 playing. The PS2 setters are
// inlined; the Wii keeps them as functions.
struct EVoiceDesc {
    u32 mFlags;   // 0x00
    f32 mLeft;    // 0x04
    f32 mRight;   // 0x08
    f32 mPitch;   // 0x0c
    bool mPlaying; // 0x10
    u8 pad_0x14[0xc];

    EVoiceDesc() { mFlags = 0; }
    void SetVolume(f32 left, f32 right)
    {
        mFlags |= 3;
        mLeft = left;
        mRight = right;
    }
    void SetLeftVolume(f32 left)
    {
        mFlags |= 1;
        mLeft = left;
    }
    void SetRightVolume(f32 right)
    {
        mFlags |= 2;
        mRight = right;
    }
    void SetPitch(f32 pitch)
    {
        mFlags |= 4;
        mPitch = pitch;
    }
    void SetPlaying(bool playing)
    {
        mFlags |= 8;
        mPlaying = playing;
    }
};

// Wii: cIGZSnd, the sound interface. Its two fields come before the vtable pointer, which
// gcc 2.95 puts after the fields of the class that declares the first virtual. The Wii's byte
// flags are words here because bool is 4 bytes on this compiler.
class cIGZSnd {
public:
    bool field_0x0;  // 0x00  the bool argument of cGZSndSys's Create functions
    f32 field_0x4;   // 0x04  its float argument

    // Wii's names. A time of -1 changes nothing.
    f32 GetTimeToPlayAt() const { return field_0x4; }
    void SetTimeToPlayAt(f32 time)
    {
        if (time != -1.0f)
            field_0x4 = time;
    }

    virtual u32 Init() = 0;
    virtual u32 AddRef() = 0;
    virtual u32 Release() = 0;
    virtual int Play() = 0;
    virtual bool IsPlaying() = 0;
    virtual int Stop() = 0;
    virtual int Pause() = 0;
    virtual int Unpause() = 0;
    virtual int Load() = 0;
    virtual int Unload() = 0;
    virtual int GetVolume() = 0;
    virtual int SetVolume(int volume) = 0;
    virtual int FadeVolume(int a, int volume, u32 time) = 0;
    virtual int GetPan() = 0;
    virtual int SetPan(int pan) = 0;
    virtual int GetFrequency() = 0;
    virtual int SetFrequency(int frequency) = 0;
    virtual int SetPosition(u32 position) = 0;
};

class cGZSnd;
class cGZMusic;

// Wii: cIGZSndSys, the sound system's interface (vtable 0x4BC840).
class cIGZSndSys {
public:
    virtual ~cIGZSndSys() {}
    virtual int Initialize() = 0;
    virtual void Update() = 0;
    virtual cGZSnd *CreateSoundEffect(u32 id, f32 a, bool b) = 0;
    virtual cGZMusic *CreateAudioStream(u32 id, bool b, f32 a) = 0;

    static cIGZSndSys *CreateInstance(); // 0x24B048
};

// Wii: cGZSndSys, the sound system: it makes the sounds and keeps them in lists
// (vtable 0x4BC488).
class cGZSndSys : public cIGZSndSys {
public:
    cGZSndSys(); // 0x24B0B0
    virtual ~cGZSndSys();
    int Initialize();
    void Update(); // 0x1F41F8
    cGZSnd *CreateSoundEffect(u32 id, f32 a, bool b);
    cGZMusic *CreateAudioStream(u32 id, bool b, f32 a);
    void killDeadSounds(); // 0x1F3E38
    void StartLoadingNextSound(); // 0x1F3F58  Wii's name
    void preloadMusic();
    void unloadMusic();

    cGZSnd *mSounds;          // 0x04  the first sound; each links to the next
    cGZMusic *mMusic;         // 0x08  the first music stream, linked the same way
    cGZMusic *mCurrentMusic;  // 0x0c  the stream _pActualAudio is playing
    int mFadeOutSteps;        // 0x10  Update counts it down and lowers the music; Stop sets 1. Name ours.
    bool field_0x14;          // 0x14  set with it
    bool mMusicPaused;        // 0x18  Wii +0x15
    s8 mSpeed;                // 0x1c  simulator global 0x10 at the last Update. Name ours.

    static void FreeUnusedSounds(); // 0x24B278
    // Wii: g_soundThatIsLoading, the sound whose sample is being read.
    static cGZSnd *g_soundThatIsLoading; // 0x50A6EC

    inline void addToList(cGZSnd *sound);
    inline void removeFromList(const cGZSnd *sound);
    inline void addToList(cGZMusic *music);
    inline void removeFromList(const cGZMusic *music);
};

// Wii: _gzSndSys, the one sound system.
extern cGZSndSys *_gzSndSys; // 0x5108F8

// Wii: cGZSnd, one sound effect: a sample from _pAudiosampleman played on a voice of
// _pActualAudio. Volume and pan run from 0 to 0x400.
class cGZSnd : public cIGZSnd {
public:
    u32 mRefCount;     // 0x0c
    bool mLoaded;      // 0x10  the sample is referenced in _pAudiosampleman
    bool field_0x14;   // 0x14  IsPlaying counts it as playing
    bool field_0x18;   // 0x18  IsPlaying counts it as playing; Stop clears it
    bool mPaused;      // 0x1c
    u32 mSampleID;     // 0x20
    EVoice *mVoice;    // 0x24
    int mVolume;       // 0x28
    int mPan;          // 0x2c
    f32 field_0x30;    // 0x30
    f32 field_0x34;    // 0x34
    int mFadeSteps;    // 0x38  FadeVolume: the time over 33; Release and SetVolume set 1
    int field_0x3c;    // 0x3c
    cGZSnd *mNext;     // 0x40  in _gzSndSys's list

    void *operator new(u32 size) { return MainHeap()->CallocWrapper(1, size, 0); }
    void operator delete(void *block) { MainHeap()->Free(block); }

    cGZSnd();
    virtual ~cGZSnd();
    u32 Init();
    u32 AddRef();
    u32 Release();
    int Play();
    bool IsPlaying();
    int Stop();
    int Pause();
    int Unpause();
    int Load();
    int Unload();
    int GetVolume();
    int SetVolume(int volume);
    int FadeVolume(int a, int volume, u32 time);
    int GetPan();
    int SetPan(int pan);
    int GetFrequency();
    int SetFrequency(int frequency);
    int SetPosition(u32 position);

    int setVolume(int volume);
    void reset();
    void getLRVolume(int volume, f32 *left, f32 *right);
    void SyncPitchWithSimulate(EVoiceDesc &desc);
    inline void SyncPitchWithSimulateInline(EVoiceDesc &desc);
};

// Wii: cGZMusic, a music stream that _pActualAudio plays one at a time. Volume runs from 0
// to 0x400 and pan from 0 to 0x400, 0x200 in the middle.
class cGZMusic : public cIGZSnd {
public:
    u32 mRefCount;     // 0x0c
    bool mPlaying;     // 0x10
    bool field_0x14;   // 0x14  cGZSndSys::CreateAudioStream's bool argument
    u32 mStreamID;     // 0x18
    int mVolume;       // 0x1c
    int mPan;          // 0x20
    f32 field_0x24;    // 0x24  its float argument
    int mFadeSteps;    // 0x28  as cGZSnd's
    cGZMusic *mNext;   // 0x2c  in _gzSndSys's list

    void *operator new(u32 size) { return MainHeap()->CallocWrapper(1, size, 0); }
    void operator delete(void *block) { MainHeap()->Free(block); }

    cGZMusic();
    virtual ~cGZMusic();
    u32 Init();
    u32 AddRef();
    u32 Release();
    int Play();
    bool IsPlaying();
    int Stop();
    int Pause();
    int Unpause();
    int Load();
    int Unload();
    int GetVolume();
    int SetVolume(int volume);
    int FadeVolume(int a, int volume, u32 time);
    int GetPan();
    int SetPan(int pan);
    int GetFrequency();
    int SetFrequency(int frequency);
    int SetPosition(u32 position);

    int setVolume(int volume);
    void reset();
    f32 getLRVolume();
    f32 getPanSetting();
};

inline void cGZSndSys::addToList(cGZSnd *sound)
{
    sound->mNext = mSounds;
    mSounds = sound;
}

inline void cGZSndSys::removeFromList(const cGZSnd *sound)
{
    cGZSnd *prev = 0;
    for (cGZSnd *s = mSounds; s != sound; s = s->mNext)
        prev = s;
    if (prev)
        prev->mNext = sound->mNext;
    else
        mSounds = sound->mNext;
}

inline void cGZSndSys::addToList(cGZMusic *music)
{
    music->mNext = mMusic;
    mMusic = music;
}

inline void cGZSndSys::removeFromList(const cGZMusic *music)
{
    cGZMusic *prev = 0;
    for (cGZMusic *m = mMusic; m != music; m = m->mNext)
        prev = m;
    if (prev)
        prev->mNext = music->mNext;
    else
        mMusic = music->mNext;
}

#endif
