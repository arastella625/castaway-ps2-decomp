#ifndef GAME_SIMULATOR_CORE_SOUNDPLAYER_H
#define GAME_SIMULATOR_CORE_SOUNDPLAYER_H

// The vtables stay external symbols, so the rebuild links the game's copies.
#pragma interface

#include "engine/manager/ESoundEventManager.h"
#include "common/EASTLTree.h"
#include "common/eastl.h"
#include "common/types.h"
#include "engine/resource/ERSoundEvent.h"
#include "game/simulator/core/AmbientScorePlayer.h"
#include "game/simulator/core/Neighborhood.h"

class ERSoundEvent;

// Wii: cSoundModeManager, the music for each game mode and the music and effects fades; cBoxX
// holds one at +0x24 (Wii +0x28). The flags are bytes on Wii and words on PS2. Field names ours.
class cSoundModeManager {
public:
    int mMode;              // 0x00  2 front end, 3 loading, 4 create a Sim, 6 build and buy
    bool mFadingOutMusic;   // 0x04
    bool mFadingInMusic;    // 0x08
    u32 mMusicFrames;       // 0x0c  the fade's step, in 1024ths of the volume
    bool mFadingOutSFX;     // 0x10
    bool mFadingInSFX;      // 0x14
    f32 mMusicVolume;       // 0x18  during a fade; 0 when there is none
    int mSFXFrames;         // 0x1c
    class EVoice *mLoadVoice;           // 0x20  the loading music's voice, sample and its ID
    class EResource *mLoadSample;       // 0x24
    u32 mLoadSampleID;      // 0x28
    int field_0x2c;         // 0x2c
    int field_0x30;         // 0x30  1
    int mTrack;             // 0x34  the last track, an index in sMusicTracks

    cSoundModeManager();           // 0x246E48
    void Pause();                  // 0x246E90
    void Unpause();                // 0x246EF0
    void FadeOutMusic(u32 frames); // 0x246F48
    void FadeOutSFX(u32 frames);   // 0x246F58
    inline void FadeOutMusicInline(u32 frames);
    inline void FadeOutSFXInline(u32 frames);
    void StartMusicTrack(const char *name, f32 scale); // 0x246F88  name ours
    void SetMode(int mode);        // 0x1EBAB0
    void UpdateMusicVolume();      // 0x1EBBD8
    void UpdateSFXVolume();        // 0x1EBF28
    void UpdateLoadMusic();        // 0x1EC1E8
    void StartBuildBuyMusic();     // 0x1EC498
    void StartCASMusic();          // 0x1EC5A8
    void Update();                 // 0x1EC6B8

    int Mode() { return mMode; }
};

class AmbientScorePlayer;
class cHitTimer;
class cTrack;
class ESimsCam;
struct EVec3;

// Wii: cBoxX, the sound mixer (0x74 bytes, from cSoundPlayer::Initialize). Its pauses are
// counted: each kind of sound starts again when the count is back at 0.
extern bool g_bBoxXIsInitted; // 0x49246C

class cBoxX {
public:
    typedef eastl::multimap<ERSoundEvent *, int, eastl::less<ERSoundEvent *>, eastl::allocator>
        InstanceMap;

    bool mInitialized;              // 0x00
    cHitTimer *mTimer;              // 0x04
    InstanceMap mInstances;         // 0x08  the objects each sound event plays from
    cSoundModeManager mModeManager; // 0x24  ChangeHouseLoadHouse::Reset fades through it
    AmbientScorePlayer *mAmbientScore; // 0x5c
    EResource *mQuickdata;               // 0x60
    int mSFXPauseCount;             // 0x64
    int mMusicPauseCount;           // 0x68
    int mAmbientPauseCount;         // 0x6c

    // PS2: inline in cSoundPlayer::Initialize.
    cBoxX()
        : mInitialized(true), mTimer(0), mAmbientScore(0), mQuickdata(0), mSFXPauseCount(0),
          mMusicPauseCount(0), mAmbientPauseCount(0)
    {
    }
    virtual ~cBoxX();      // 0x246968
    virtual void Update(u32 time); // 0x1E95E0
    // Wii's name: the camera's position and facing, for the ambient score's ear.
    static void GetListenerPosAndDir(const ESimsCam *camera, EVec3 &position, EVec3 &direction); // 0x1EB8F8
    static int CalculateSurroundVol(const EVec3 &listener, const EVec3 &direction, const EVec3 &position,
        f32 near, f32 far, int &a, int &b, int &c, int &d); // 0x1E9C68  Wii's name
    // Wii's names. The four volumes are the surround speakers'; person is the Sim's ID or 0.
    static int GetSurroundVol(EVec3 &position, f32 near, f32 far, int &a, int &b, int &c, int &d, int person); // 0x1E9A00
    // The same for an ambient sound: the loudest of the score's listeners.
    static int GetSurroundVol(const AmbientScorePlayer *score, EVec3 &position, f32 near, f32 far, int &a, int &b, int &c,
        int &d); // 0x1E97A0
    static void ConvertSurroundToVolPan(int a, int b, int c, int d, int &volume, int &pan); // 0x2469E8  Wii's name
    static int GetInstanceSurroundVol(int id, u8 near, u8 far, int &a, int &b, int &c, int &d);      // 0x1E9FA8
    // Wii: the cTrack overload, inlined on PS2 (GetSndobSurroundVols).
    static inline int GetInstanceSurroundVol(int id, cTrack *track, int &a, int &b, int &c, int &d); // cBoxX.cpp
    static int GetInstanceVolNoPan(int id, cTrack *track, int &volume); // 0x1EA190
    int GetSndobSurroundVols(ERSoundEvent *event, int &a, int &b, int &c, int &d); // 0x1EB618

    int Init();     // 0x1E9330
    int Shutdown(); // 0x1E9440
    void Event(int type, int a, int sourceID, ERSoundEvent *event, f32 b, bool c); // 0x1EA458
    // Wii: GetAmbientScoreVolume and SetAmbientScoreVolume, inline here.
    int GetAmbientScoreVolume()
    {
        if (mAmbientScore)
            return mAmbientScore->GetVolume();
        return 0;
    }
    void SetAmbientScoreVolume(int volume)
    {
        if (mAmbientScore)
            mAmbientScore->SetVolume(volume);
    }
    // The modes run only once Init has finished. Name ours; inline in cSoundPlayer::Update, which
    // loads the cBoxX before the test.
    void UpdateModeManager()
    {
        if (g_bBoxXIsInitted)
            mModeManager.Update();
    }
    // Wii: MappedEvent, inline here: the event's own type says which Event it is.
    void MappedEvent(ERSoundEvent *event, int source, f32 volume, bool looped)
    {
        Event(event->mType, 0, source, event, volume, looped);
    }
    void Pause();          // 0x246BD0
    void Unpause();        // 0x246C08
    void PauseSFX();       // 0x246C40
    void UnpauseSFX();     // 0x246CA8
    void PauseAmbient();   // 0x246D10  the name list has the two swapped
    void UnpauseAmbient(); // 0x1EB850
    void PauseMusic();     // 0x246DB0
    void UnpauseMusic();   // 0x246DF8
    void LoadQdataTables(); // 0x2469E0
    void UpdateSndobVolPan(ERSoundEvent *event); // 0x246B18
    void UpdateSndobVolPan(const InstanceMap::iterator &first, const InstanceMap::iterator &last); // 0x1EB408
    void CheckForTooManySounds(); // 0x1EB168
    void KillSource(int source);  // 0x1EB280
    void SetAmbientScore(int mode); // 0x1EACB0
    void UpdateAllSndobVolPan();  // 0x1EB028
    void AddToInstanceMap(ERSoundEvent *event, int source); // 0x1EAF08
    // Wii: FindSndobInstancePair, inline here.
    InstanceMap::iterator FindSndobInstancePair(ERSoundEvent *event, int source)
    {
        InstanceMap::iterator first = mInstances.lower_bound(event);
        InstanceMap::iterator last = mInstances.upper_bound(event);
        InstanceMap::iterator i(first);
        while (i != last) {
            if ((*i).second == source)
                return i;
            i++;
        }
        return mInstances.end();
    }
};

extern cBoxX *g_pBoxX; // 0x5108F0
extern class cIGZSndSys *g_pSndSys; // 0x5108F4

// Wii: the sound event resource manager. AddRefAsync is a virtual that PS2 calls directly
// on this object.
extern ESoundEventManager g_soundeventman; // 0x590180

class EClock;

// Wii: _pClockMan, the clock manager. Only the slot EClock::GetSec calls is declared.
class EClockManager {
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot3();
    virtual f32 GetSec(EClock *clock); // PS2 +0x28, Wii +0x18
};

extern EClockManager *_pClockMan; // 0x4A0678

// Wii: EClock (16 bytes).
class EClock {
public:
    u32 pad_0x0[4];

    f32 GetSec() { return _pClockMan->GetSec(this); }
};

extern EClock _sysclock; // 0x57B2E8

// Wii: SoundEventInfo, one queued play (0x14 bytes on PS2).
struct SoundEventInfo {
    int mSource;   // 0x00  the object ID the sound comes from
    u32 mEventID;  // 0x04
    f32 mTime;     // 0x08  _sysclock's seconds when queued
    int mVolume;   // 0x0c
    bool mLooped;  // 0x10

    SoundEventInfo() : mSource(0), mEventID(0), mTime(0.0f), mVolume(0), mLooped(false) {}
};

// Wii: cSoundPlayer. The flags are bytes on Wii.
class cSoundPlayer {
public:
    bool mInitialized;   // 0x00  Initialize sets it. Names ours but IsPaused's.
    class cIGZSndSys *mSndSys; // 0x04
    bool mEnabled;       // 0x08
    bool mPaused;        // 0x0c
    typedef eastl::list<SoundEventInfo, eastl::allocator> Queue;
    Queue::iterator mCurrent; // 0x10  the play Update or KillSourceEvent has reached
    u32 pad_0x14;
    Queue mQueue;        // 0x18  Wii +0x14

    bool IsPaused() const { return mPaused; }
    void Initialize();   // 0x1EEDE8
    // Wii's names; both inlined on PS2 (Globs::Shutdown).
    inline void Shutdown();
    inline ~cSoundPlayer();
    void Update();       // 0x1EF118
    void KillSourceEvent(int source); // 0x1EEF38
    int GetGameMode();   // 0x24A008
    void QuietAll();     // 0x24A078
    void EnableSound(bool enable); // 0x24A028  Wii's name
    void PauseMusic();   // 0x24A3C0
    void NotifyViewChange(); // 0x24A570
    int GetSFXVolume();  // 0x24A5C8
    int GetMusicVolume(); // 0x24A5D8
    void SetSFXVolume(int volume); // 0x24A6D8
    // Wii: SetGameMode(snd::eMode); ChangeHouseLoadHouse::Reset passes 3.
    void SetGameMode(int mode); // 0x249FB8
    void PauseSounds();         // 0x24A430, Wii's name
    void ResumeSounds();        // 0x24A4D0, Wii's name
    // Named from O2TTarget::RestoreAudioOptions, which calls the four in the Wii's order.
    void SetOldFXVolume(int volume);   // 0x24A5E8
    void SetMusicVolume(int volume);   // 0x24A680
    void SetVOXVolume(int volume);     // 0x24A730
    void SetAmbientVolume(int volume); // 0x24A788

    // Wii: QuietBySourceID, inlined on PS2: event 0x17 for the source.
    void QuietBySourceID(int sourceID)
    {
        if (!mInitialized || !mEnabled)
            return;
        g_pBoxX->Event(0x17, 0, sourceID, 0, 0.0f, false);
    }
    void PlayBySource(const char *name, s16 source, int volume, bool looped); // 0x24A200
    void PerhapsPlayFootstep(const char *name, s16 source); // 0x1EF2E8, Wii's name
    // Wii: PlayBySource(u32, s16, int, bool), inlined on PS2 (TryPlaySound). Queues a play
    // of the event from the source; nothing when the player is off, there is no event, or
    // the source is -2.
    void PlayBySource(u32 eventID, s16 source, int volume, bool looped); // 0x24A0D8
    void PlayBySourceInline(u32 eventID, s16 source, int volume, bool looped)
    {
        if (!mInitialized || !mEnabled || eventID == 0 || source == -2)
            return;
        g_soundeventman.AddRefAsync(eventID);
        SoundEventInfo info;
        info.mEventID = eventID;
        info.mSource = source;
        info.mTime = _sysclock.GetSec();
        info.mVolume = volume;
        info.mLooped = looped;
        mQueue.push_back(info);
    }
};

inline cSoundPlayer *GetSoundPlayer()
{
    return Globs::pSound;
}

#endif
