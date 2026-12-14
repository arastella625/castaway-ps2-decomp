#ifndef GAME_SIMULATOR_CORE_SOUNDPLAYER_H
#define GAME_SIMULATOR_CORE_SOUNDPLAYER_H

#include "engine/manager/ESoundEventManager.h"
#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/core/Neighborhood.h"

class ERSoundEvent;

// Wii: cSoundModeManager, the music and effects fades; cBoxX holds one at +0x24 (Wii +0x28).
// PS2 keeps each fade's flag and length 0xC bytes further on than the Wii.
class cSoundModeManager {
public:
    void FadeOutMusic(u32 frames); // 0x246F48
    void FadeOutSFX(u32 frames);   // 0x246F58
};

// Wii: cBoxX, the sound mixer. Only the call Cleanup reaches is here.
class cBoxX {
public:
    u8 pad_0x0[0x24];
    cSoundModeManager mModeManager; // 0x24  ChangeHouseLoadHouse::Reset fades through it
    void Event(int type, int a, int sourceID, ERSoundEvent *event, f32 b, bool c); // 0x1EA458
};

extern cBoxX *g_pBoxX; // 0x5108F0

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
    int mLooped;   // 0x10  a byte on Wii, a word on PS2 (sw)

    SoundEventInfo() : mSource(0), mEventID(0), mTime(0.0f), mVolume(0), mLooped(0) {}
};

// Wii: cSoundPlayer. The two words QuietBySourceID tests are bytes on Wii.
class cSoundPlayer {
public:
    int field_0x0; // 0x00
    int field_0x4; // 0x04
    int field_0x8; // 0x08
    u32 pad_0xc[3];
    eastl::list<SoundEventInfo, eastl::allocator> mQueue; // 0x18  Wii +0x14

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
        if (field_0x0 == 0 || field_0x8 == 0)
            return;
        g_pBoxX->Event(0x17, 0, sourceID, 0, 0.0f, false);
    }
    void PlayBySource(const char *name, s16 source, int volume, bool looped); // 0x24A200
    // Wii: PlayBySource(u32, s16, int, bool), inlined on PS2 (TryPlaySound). Queues a play
    // of the event from the source; nothing when the player is off, there is no event, or
    // the source is -2.
    void PlayBySource(u32 eventID, s16 source, int volume, int looped)
    {
        if (field_0x0 == 0 || field_0x8 == 0 || eventID == 0 || source == -2)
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
