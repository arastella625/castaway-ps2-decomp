#ifndef GAME_SIMULATOR_CORE2_HITMAN_H
#define GAME_SIMULATOR_CORE2_HITMAN_H

#include "common/eastl.h"
#include "common/types.h"

class ERSoundEvent;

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

    int Volume() const { return mVolume; }
    int SetVolume(int volume); // 0x1A3350
};

// Wii: cSampleChannel, the voice a track plays through. Only what cTrack calls is declared.
class cSampleChannel {
public:
    int SetVolume(int volume); // 0x1DBF98
    int SetPan(int pan);       // 0x1DBFF0
};

// Wii: cTrack, one sound that is playing. Fields from cTrack's own accessors (Track.cpp); the
// Wii has a vptr first, so its offsets are 4 more.
class cTrack {
public:
    ERSoundEvent *mEvent;      // 0x00
    u32 pad_0x4[0x13];         // 0x04
    cSampleChannel *mChannel;  // 0x50
    u32 pad_0x54[9];           // 0x54
    int mPan;                  // 0x78

    // Wii: SetRegister. The CSV's name for 0x1A3E88, cTrack::Kill, is wrong: the Wii's
    // SetVolume (register 9), SetPan (10) and OnEndPlaying (0x11) call it with two arguments.
    int SetRegister(int reg, int value); // 0x1A3E88
    int SetVolume(int volume);           // 0x1DBD30
    int SetPan(int pan);                 // 0x1DBD50
    int UpdateVolPan();                  // 0x1DBD70
    int OnEndPlaying();                  // 0x1DB838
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
    u8 pad_0x5c[0x1088 - 0x5c];

    cHitMan();  // 0x1A3408
    ~cHitMan(); // 0x1DB5A8
    int Init();     // 0x1DB530
    int Shutdown(); // 0x1A34E0
    cHitControlGroup *ControlGroup(int id); // 0x1A3218
    int RegisterSourceDataRequestHandler(bool (*handler)(int, int, int *)); // 0x1DB508
    void DuckMapRemoveAll(); // 0x1DB700
    void TimerCallback();    // 0x1A36A0  Wii's name; cBoxX::Update calls it each frame

    cSoundCache *GetSoundCache() { return mSoundCache; }
    int NumActiveTracks() const { return mActiveTracks.size(); }
    eastl::list<cTrack *, eastl::allocator> *ActiveTrackList() { return &mActiveTracks; }
};

extern cHitMan *g_pHitMan; // 0x510590

#endif
