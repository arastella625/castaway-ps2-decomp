#ifndef GAME_SIMULATOR_CORE_SYNCAUDIO_H
#define GAME_SIMULATOR_CORE_SYNCAUDIO_H

// The vtables stay external symbols, so the rebuild links the game's copies.
#pragma interface

#include "common/types.h"
#include "base/core/EThreadMutex.h"

class EResource;
class EVoice;

// Wii: SyncSoundChannel, one voice of a sync audio channel. PS2 vtable 0x4A6E50.
class SyncSoundChannel {
public:
    EVoice *mVoice; // 0x00
    bool mPlaying;  // 0x04  a sample is bound to the voice
    f32 mLeft;      // 0x08
    f32 mRight;     // 0x0c

    SyncSoundChannel() : mVoice(0), mPlaying(false), mLeft(1.0f), mRight(1.0f) {}
    virtual ~SyncSoundChannel() {} // 0x102338

    // Stops the sample and gives the voice back. Name ours.
    void Release();
};

// Wii: SyncSoundSample, a sample held for sync audio. PS2 vtable 0x4A6E68.
class SyncSoundSample {
public:
    u32 mID;              // 0x00
    EResource *mResource; // 0x04

    SyncSoundSample() : mID(0), mResource(0) {}
    virtual ~SyncSoundSample() {} // 0x102308
};

// One queued command, 16 bytes. Only its reset values are known.
struct SyncAudioCommand {
    int field_0x0; // 0x00  0
    int field_0x4; // 0x04  -1
    f32 field_0x8; // 0x08  0
    f32 field_0xc; // 0x0c  0

    void Clear()
    {
        field_0x4 = -1;
        field_0x8 = 0.0f;
        field_0xc = 0.0f;
        field_0x0 = 0;
    }
};

// A channel the primitive has reserved.
struct EdithChannel {
    s16 mOwner;   // 0x00  the value the primitive reserved it with, 0 when free
    s16 mChannel; // 0x02  what ReserveSoundChannel returned, or -1
};

// A sample the primitive has asked for.
struct EdithSample {
    u32 mID;       // 0x00
    s16 mRefCount; // 0x04
    bool mLoaded;  // 0x08
};

// Wii: SyncAudio, the singleton behind the sync audio primitive: twelve voices, two to a
// channel, and twelve samples. PS2 vtable 0x4A6E38, 0x3B8 bytes.
class SyncAudio {
public:
    SyncSoundChannel mChannels[12];        // 0x000
    SyncSoundSample mSamples[12];          // 0x0f0
    SyncAudioCommand mPending[6];          // 0x180
    SyncAudioCommand mQueues[2][6];        // 0x1e0
    SyncAudioCommand *mWriteQueue;         // 0x2a0
    SyncAudioCommand *mReadQueue;          // 0x2a4
    int field_0x2a8;                       // 0x2a8
    int field_0x2ac;                       // 0x2ac
    int field_0x2b0;                       // 0x2b0
    int field_0x2b4;                       // 0x2b4
    u8 pad_0x2b8[0x10];
    bool field_0x2c8;                      // 0x2c8
    bool field_0x2cc;                      // 0x2cc
    u8 pad_0x2d0[0x4];
    f32 field_0x2d4;                       // 0x2d4
    EMutex mMutex;                         // 0x2d8
    EdithChannel mEdithChannels[12];       // 0x2f0
    EdithSample mEdithSamples[12];         // 0x320
    int mErrorCode;                        // 0x3b0

    SyncAudio();                               // 0x100100
    static SyncAudio *s_pInstance; // 0x491E80
    static SyncAudio *Instance()
    {
        if (!s_pInstance)
            s_pInstance = new SyncAudio();
        return s_pInstance;
    }

    virtual ~SyncAudio();                      // 0x102378
    int ReserveSoundChannel();                 // 0x1001F8  -1 for none
    void ReleaseSoundChannel(int channel);     // 0x100368
    bool PreloadSyncSample(u32 sample);        // 0x1004C0
    bool IsLoadedSyncSample(u32 sample);       // 0x1005D0
    void ClearCommandQueue();                  // 0x100700
    void ActuallyPlaySyncSample(u32 sample, int voice, f32 left, f32 right); // 0x100798
    void CleanUpAllChannelsAndSamples();       // 0x1009D0
    // The primitive: 1 when done, 0 to try again, -1 for the code GetErrorCode gives.
    long TrySyncAudio(s16 command, int sample, s16 owner, s16 &channel); // 0x100B20
    void ClearEdithTrackingData();             // 0x102488
    int GetErrorCode();                        // 0x1024E8

    // Inlined on PS2.
    void PlaySyncSample(u32 sample, int channel, f32 left, f32 right)
    {
        EMutexLock lock(&mMutex);
        ActuallyPlaySyncSample(sample, channel * 2, left, right);
    }
    void UnloadSyncSample(u32 sample);
};

#endif
