#ifndef GAME_SIMULATOR_CORE2_HITMAN_H
#define GAME_SIMULATOR_CORE2_HITMAN_H

// The vtables stay external symbols, so the rebuild links the game's copies.
#pragma interface

#include "common/eastl.h"
#include "common/types.h"
#include "engine/resource/ResourceTArray.h"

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
    int Start() // inlined on PS2 (cBoxX::Init)
    {
        mRunning = 1;
        return Update();
    }
    int GetElapsedTime() const { return mCount; } // Wii's name
    // Wii's name: counts frames while running. The name list has it as Start, which cBoxX::Init
    // has inlined with a call to this one. cBoxX::Update has it inlined.
    int Update(); // 0x1E5D60
    void UpdateInline()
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
    inline void CreateSnd();                                 // Wii's name; Track.cpp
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
    int NoteOn();              // 0x1DC050  plays the sound, no earlier than now
};

// Wii: TrackDataReader, a position in a sound event's track data.
struct TrackDataReader {
    const void *mData; // 0x00
    int mPos;          // 0x04

    TrackDataReader() : mData(0), mPos(0) {}
    ~TrackDataReader() { mData = 0; }
    TrackDataReader &operator=(const void *data)
    {
        mData = data;
        mPos = 0;
        return *this;
    }
    TrackDataReader &operator=(TrackDataReader &other)
    {
        mData = other.mData;
        mPos = other.mPos;
        return *this;
    }
};

// Wii: cTrack, one sound that is playing. Fields from cTrack's own accessors (Track.cpp); the
// Wii has a vptr first, so its offsets are 4 more.
class cTrack {
public:
    ERSoundEvent *mEvent;      // 0x00
    int field_0x4;             // 0x04
    int field_0x8;             // 0x08
    cSamplePatch *mPatch;      // 0x0c  Wii +0x10
    SndEvtHit *mHit;               // 0x10  the event's first hit, or null; name ours
    int mStartCount;           // 0x14  the hit timer's count when it was unpaused; name ours
    TrackDataReader mReader;   // 0x18  back at StartPos after Kill
    TrackDataReader mReader2;  // 0x20
    TrackDataReader mReader3;  // 0x28
    int mPlaying;              // 0x30  Wii: IsPlaying, inlined on PS2
    int mPaused;               // 0x34  Wii +0x38
    // Wii: SetCompareFlags. Names ours.
    int mEqual;                // 0x38
    int mGreater;              // 0x3c
    int mLess;                 // 0x40
    bool field_0x44;           // 0x44  cSamplePatch's last argument (Wii: a byte at 0x3f)
    int field_0x48;            // 0x48
    f32 field_0x4c;            // 0x4c
    cSampleChannel *mChannel;  // 0x50
    // Registers 1 to 8 and on (RegisterVal, SetRegister); 10 is the pan. Kill clears all but the
    // two in between.
    int mRegisters[8];         // 0x54
    int field_0x74;            // 0x74
    int mPan;                  // 0x78
    // Wii: s_maxSfxDuckPri and the next three: sounds of a lower priority are ducked.
    static bool s_superDuckEnabled; // 0x4922F4  silences them instead of halving them
    static u8 s_maxSfxDuckPri;      // 0x4922F8
    static u8 s_maxVoxDuckPri;      // 0x4922F9
    static u8 s_maxMusicDuckPri;    // 0x4922FA
    int field_0x7c;            // 0x7c  the hit's first sample (a SndEvtHitPatch *)
    int field_0x80;            // 0x80
    int field_0x84;            // 0x84
    int field_0x88;            // 0x88
    int field_0x8c;            // 0x8c
    int field_0x90;            // 0x90
    // vtable pointer             0x94  cSoundCache::Shutdown deletes tracks through it

    cTrack(ERSoundEvent *event);         // 0x1A39B0
    void HandleTimerCallback();          // 0x1A3AB0  Wii's name
    int DoCommand();                     // 0x1A3FD0  Wii's name
    // Wii's name, inlined on PS2, where the message is gone and only this is left.
    void HandleTrackFlowError() { Kill(); }
    virtual ~cTrack();                   // 0x1DB780

    // Wii: SetRegister. The CSV's name for 0x1A3E88, cTrack::Kill, is wrong: the Wii's
    // SetVolume (register 9), SetPan (10) and OnEndPlaying (0x11) call it with two arguments.
    int SetRegister(int reg, int value); // 0x1A3E88
    int SetVolume(int volume);           // 0x1DBD30
    int SetPan(int pan);                 // 0x1DBD50
    int UpdateVolPan();                  // 0x1DBD70
    int OnEndPlaying();                  // 0x1DB838
    inline int OnStartPlaying();         // Track.cpp
    int PlayPause(int a, int b, int c, f32 d); // 0x1A3C40  Wii's name
    int Pause();                         // 0x1DB890  Wii's name
    int Unpause();                       // 0x1DB8F0
    // The bodies of Pause, Unpause and Kill, for cSoundCache, which has them inlined
    // (SoundCache.cpp).
    inline int PauseInline();
    inline int UnpauseInline();
    inline int KillInline();
    inline int GetControlGroupInline();
    // Stops the sound and rewinds the track.
    int Kill();                          // 0x1DBA30  Wii's name
    int RegisterVal(int reg);            // 0x1DBAF0  Wii's name
    void SetCompareFlags(int a, int b);  // 0x1DBB90  Wii's name; the CSV had it as NoteOff
    int NoteOn();                        // 0x1DBBB0
    int NoteOff();                       // 0x1DBD08
    // Frees the patch and channel, then makes them again from a new one, if there is one.
    int SetPatch(const SndEvtHitPatch *patch, f32 a); // 0x1DBC18
    inline void *StartPos(); // Track.cpp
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
    void KillAll();        // 0x1A5EE8  Wii's name
    void CleanupIdleTracks();       // 0x1A5A00  Wii's name
    void UpdateDuckingPriorities(); // 0x1A5E10  Wii's name
    void printTrackList(); // 0x1DC468  Wii's name
    bool IsInMemory(const cTrack *track) const;              // 0x1DC408
    bool IsInMemory(const ERSoundEvent *event) const;        // 0x1DC428
};

// Wii: cHitMan, which runs the tracks (0x1088 bytes, from cBoxX::Init).
class cHitMan {
public:
    eastl::list<cTrack *, eastl::allocator> mActiveTracks; // 0x00
    // Where TimerCallback is in the list; RemoveFromUpdateList moves it past what it removes.
    eastl::list<cTrack *, eastl::allocator>::iterator mUpdatePos; // 0x0c
    cHitTimer mTimer;         // 0x10  Wii: Timer
    int mReady;               // 0x18  Init sets it
    typedef eastl::map<int, cHitControlGroup *, eastl::less<int>, eastl::allocator> ControlGroupMap;
    typedef eastl::map<cTrack *, int, eastl::less<cTrack *>, eastl::allocator> DuckMap;
    ControlGroupMap mControlGroups; // 0x1c
    bool (*mDataHandler)(int, int, int *); // 0x38  RegisterSourceDataRequestHandler; name ours
    DuckMap mDuckMap;         // 0x3c  Wii: DuckMapSetSndobPri, each ducking track's priority
    cSoundCache *mSoundCache; // 0x58
    // Both builds index this from +0x5C as [group + 10] (Wii: SequenceGroupTrackId and
    // SetSequenceGroupTrackId), so the sequence groups' tracks start at slot 10. Init
    // clears groups -10 to 0x400, which is the rest of the object.
    ERSoundEvent *mGroupTracks[0x40b]; // 0x5c

    cHitMan();  // 0x1A3408
    ~cHitMan(); // 0x1DB5A8
    int Init();     // 0x1DB530
    int Shutdown(); // 0x1A34E0
    cHitControlGroup *ControlGroup(int id); // 0x1A3218
    int RegisterSourceDataRequestHandler(bool (*handler)(int, int, int *)); // 0x1DB508
    void DuckMapRemoveAll(); // 0x1DB700
    int DuckMapMaxPri();     // 0x1DB668  Wii's name
    void TimerCallback();    // 0x1A36A0  Wii's name; cBoxX::Update calls it each frame
    void SetSequenceGroupTrackId(int group, ERSoundEvent *event); // 0x1DB640
    int RemoveFromUpdateList(const cTrack *track); // 0x1A3768  Wii's name; 0 when it wasn't there
    void UpdateActiveTrackVolumes();               // 0x1A35F8  Wii's name

    void DuckMapSetSndobPri(cTrack *track, int priority); // 0x1A3820  Wii's name
    // Wii: AddToUpdateList, inlined on PS2 (cTrack::Unpause).
    int AddToUpdateList(cTrack *track)
    {
        RemoveFromUpdateList(track);
        mActiveTracks.push_back(track);
        return 1;
    }

    cHitTimer *Timer() { return &mTimer; }
    cSoundCache *GetSoundCache() { return mSoundCache; }
    int NumActiveTracks() const { return mActiveTracks.size(); }
    eastl::list<cTrack *, eastl::allocator> *ActiveTrackList() { return &mActiveTracks; }
};

extern cHitMan *g_pHitMan; // 0x510590

#endif
