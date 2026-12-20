#ifndef GAME_SIMULATOR_CORE2_HITMAN_H
#define GAME_SIMULATOR_CORE2_HITMAN_H

#include "common/eastl.h"
#include "common/types.h"

class ERSoundEvent;
class cIGZSnd;
struct SndEvtHitPatch;

// Wii: cHitTimer, a frame counter (8 bytes). Field names ours.
class cHitTimer {
public:
    int mRunning; // 0x00
    int mCount;   // 0x04

    // Wii: Init and Stop, inlined on PS2 (cBoxX::Init and Shutdown).
    int Init()
    {
        mRunning = 1;
        mCount = 0;
        return 1;
    }
    int Stop()
    {
        mRunning = 0;
        return 1;
    }
    int Start();    // 0x1E5D60
    // Wii: Update, inlined on PS2 (cBoxX::Update): counts frames while running.
    void Update()
    {
        if (mRunning)
            mCount++;
    }
    int Shutdown(); // 0x1DB4C0
};

// Wii: cHitControlGroup, the volume shared by one kind of sound. The sound code uses 1 for the
// effects, 2 for the music and 3 for the voices (cSoundModeManager::UpdateSFXVolume).
class cHitControlGroup {
public:
    int mID;     // 0x00
    int mVolume; // 0x04  0 to 0x400

    cHitControlGroup(int id); // 0x1DB518
    int Volume() const { return mVolume; }
    int SetVolume(int volume); // 0x1A3350
};

class cSampleChannel;

// Wii: cSamplePatch, one sample of a sound event's hit, and the sound made from it. Field names
// ours unless said.
class cSamplePatch {
public:
    int field_0x0;    // 0x00
    u32 mSampleID;    // 0x04  the hit patch's sample (SndEvtHitPatch +4)
    int field_0x8;    // 0x08  the hit patch's first word
    int mLooped;      // 0x0c  Wii: SetLooped
    f32 field_0x10;   // 0x10
    bool field_0x14;  // 0x14
    cIGZSnd *mSnd;    // 0x18  Wii: TempGetSnd; FreeSnd releases it

    cSamplePatch(const SndEvtHitPatch *patch, f32 a, bool b); // 0x1DBE10
    ~cSamplePatch();                                         // 0x1DBE40
    void SetLooped(int looped);                              // 0x1DBE98
    int FreeSnd();                                           // 0x1DBEA0
    cSampleChannel *CreateChannel();                         // 0x1DBEE8
    cIGZSnd *TempGetSnd() { return mSnd; }
};

// Wii: cSampleChannel, the voice a track plays through: a patch and the sound playing it.
class cSampleChannel {
public:
    cSamplePatch *mPatch; // 0x00
    cIGZSnd *mSnd;        // 0x04  NoteOff releases it

    cSampleChannel(cSamplePatch *patch);       // 0x1DBF20
    ~cSampleChannel();                         // 0x1DBF50
    int SetChannelPatch(cSamplePatch *patch);  // 0x1A58E8  Wii's name
    int SetVolume(int volume); // 0x1DBF98
    int Shutdown();            // 0x1DBFD0
    int SetPan(int pan);       // 0x1DBFF0
    int NoteOff();             // 0x1DC100
    bool IsPlaying();          // 0x1DC148
    // Both act on the patch's sound, not the channel's.
    int Pause();               // 0x1DC180
    int Unpause();             // 0x1DC1C8
};

// Wii: cTrack, one sound that is playing. Fields from cTrack's own accessors (Track.cpp); the
// Wii has a vptr first, so its offsets are 4 more.
class cTrack {
public:
    ERSoundEvent *mEvent;      // 0x00
    u32 pad_0x4[0xb];          // 0x04
    int mPlaying;              // 0x30  Wii: IsPlaying, inlined on PS2
    int mPaused;               // 0x34  Wii +0x38
    u32 pad_0x38[6];           // 0x38
    cSampleChannel *mChannel;  // 0x50
    u32 pad_0x54[9];           // 0x54
    int mPan;                  // 0x78
    u32 pad_0x7c[6];           // 0x7c
    // vtable pointer             0x94  cSoundCache::Shutdown deletes tracks through it

    virtual ~cTrack();

    // Wii: SetRegister. The CSV's name for 0x1A3E88, cTrack::Kill, is wrong: the Wii's
    // SetVolume (register 9), SetPan (10) and OnEndPlaying (0x11) call it with two arguments.
    int SetRegister(int reg, int value); // 0x1A3E88
    int SetVolume(int volume);           // 0x1DBD30
    int SetPan(int pan);                 // 0x1DBD50
    int UpdateVolPan();                  // 0x1DBD70
    int OnEndPlaying();                  // 0x1DB838
    int Pause();                         // 0x1DB890  Wii's name
    int IsPlaying() const { return mPlaying; }
    int GetArgsType();                   // 0x1DBDF8
    int Stop();                   // 0x1DB990
    int GetControlGroup();        // 0x1DBDE0
    int CalculateCurrentVolume(); // 0x1A5760
    // Wii's names: the sound's distances in quarter tiles, bytes of its event (cBoxX::GetSndobSurroundVols).
    u8 GetMinRange();             // 0x1DBDC0
    u8 GetMaxRange();             // 0x1DBDD0
};

// Wii: cSoundCache, the tracks by sound event (0x104 bytes).
class cSoundCache {
public:
    cTrack *mTracks[0x40]; // 0x000
    int field_0x100;       // 0x100

    cSoundCache();                          // 0x1DC210
    ~cSoundCache();                         // 0x1DC248
    void Shutdown();                        // 0x1DC2D8  deletes every track
    void onTrackDelete(const cTrack *track); // 0x1DC290  forgets it
    void PauseGroup(int group);                              // 0x1DC338
    void UnpauseGroup(int group);                            // 0x1A5FE8
    cTrack *GetTrackObject(ERSoundEvent *event, bool create); // 0x1A60F0
    bool IsInMemory(const cTrack *track) const;              // 0x1DC408
};

// Wii: cHitMan, which runs the tracks (0x1088 bytes, from cBoxX::Init).
class cHitMan {
public:
    eastl::list<cTrack *, eastl::allocator> mActiveTracks; // 0x00
    u8 pad_0xc[0x58 - 0xc];
    cSoundCache *mSoundCache; // 0x58
    // Both builds index this from +0x5C as [group + 10] (Wii: SequenceGroupTrackId and
    // SetSequenceGroupTrackId), so the sequence groups' tracks start at slot 10. The extent is
    // not known.
    ERSoundEvent *mGroupTracks[0x20]; // 0x5c
    u8 pad_0xdc[0x1088 - 0xdc];

    cHitMan();  // 0x1A3408
    ~cHitMan(); // 0x1DB5A8
    int Init();     // 0x1DB530
    int Shutdown(); // 0x1A34E0
    cHitControlGroup *ControlGroup(int id); // 0x1A3218
    int RegisterSourceDataRequestHandler(bool (*handler)(int, int, int *)); // 0x1DB508
    void DuckMapRemoveAll(); // 0x1DB700
    void TimerCallback();    // 0x1A36A0  Wii's name; cBoxX::Update calls it each frame
    void SetSequenceGroupTrackId(int group, ERSoundEvent *event); // 0x1DB640
    void RemoveFromUpdateList(const cTrack *track); // 0x1A3768  Wii's name

    cSoundCache *GetSoundCache() { return mSoundCache; }
    int NumActiveTracks() const { return mActiveTracks.size(); }
    eastl::list<cTrack *, eastl::allocator> *ActiveTrackList() { return &mActiveTracks; }
};

extern cHitMan *g_pHitMan; // 0x510590

#endif
