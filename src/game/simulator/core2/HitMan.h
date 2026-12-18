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

// Wii: cTrack, one sound that is playing. Only what cBoxX calls is declared.
class cTrack {
public:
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
