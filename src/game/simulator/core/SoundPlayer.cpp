#include "game/simulator/core/SoundPlayer.h"

#include "common/EGlobal.h"
#include "engine/core/EAudio.h"
#include "engine/resource/ERSoundEvent.h"
#include "game/simulator/core/cGZSnd.h"
#include "game/ui/core/OptionsRecon.h"

// cBoxX's initialized flag. Wii: g_bBoxXIsInitted.

// 0x249FB8. Wii: SetGameMode(snd::eMode). The Wii also ignores it while a movie plays.
void cSoundPlayer::SetGameMode(int mode)
{
    if (mEnabled && mInitialized && g_pBoxX)
        g_pBoxX->Event(0x24, mode, 0, 0, 0.0f, false);
}

// 0x24A008. Wii: GetGameMode.
int cSoundPlayer::GetGameMode()
{
    if (g_pBoxX)
        return g_pBoxX->mModeManager.Mode();
    return 3;
}

// 0x24A078. Wii: QuietAll.
void cSoundPlayer::QuietAll()
{
    if (mInitialized && mEnabled) {
        mCurrent = mQueue.end();
        g_pBoxX->Event(0x14, 0, 0, 0, 0.0f, false);
    }
}

// 0x24A0D8. Wii: PlayBySource(u32, s16, int, bool).
void cSoundPlayer::PlayBySource(u32 eventID, s16 source, int volume, bool looped)
{
    PlayBySourceInline(eventID, source, volume, looped);
}

// 0x24A200. Wii: PlayBySource(const char *, s16, int, bool), by the event's name.
void cSoundPlayer::PlayBySource(const char *name, s16 source, int volume, bool looped)
{
    if (!mInitialized || !mEnabled || !name || source == -2)
        return;
    PlayBySourceInline(EResourceManager::CalcId(name, true), source, volume, looped);
}

// Wii's name. -2 is no object.
void cSoundPlayer::PerhapsPlayFootstep(const char *name, s16 source)
{
    if (!mInitialized || !mEnabled || source == -2)
        return;
    PlayBySourceInline(EResourceManager::CalcId(name, true), source, -400, true);
}

// 0x24A3C0. Wii: PauseMusic.
void cSoundPlayer::PauseMusic()
{
    if (mInitialized && mEnabled) {
        if (g_pBoxX)
            g_pBoxX->Event(0x33, 0, 0, 0, 0.0f, false);
        NotifyViewChange();
    }
}

// 0x24A430. Wii: PauseSounds.
void cSoundPlayer::PauseSounds()
{
    mPaused = true;
    if (mInitialized && mEnabled) {
        if (g_pBoxX) {
            g_pBoxX->Event(0x2f, 0, 0, 0, 0.0f, false);
            g_pBoxX->Event(0x15, 0, 0, 0, 0.0f, false);
        }
        NotifyViewChange();
    }
}

// 0x24A4D0. Wii: ResumeSounds.
void cSoundPlayer::ResumeSounds()
{
    if (mInitialized && mEnabled) {
        if (g_pBoxX) {
            g_pBoxX->Event(0x30, 0, 0, 0, 0.0f, false);
            g_pBoxX->Event(0x16, 0, 0, 0, 0.0f, false);
        }
        NotifyViewChange();
    }
    mPaused = false;
}

// 0x24A570. Wii: NotifyViewChange.
void cSoundPlayer::NotifyViewChange()
{
    if (mInitialized && mEnabled)
        g_pBoxX->Event(0x2e, 0, 0, 0, 0.0f, false);
}

// 0x24A5C8. Wii: GetSFXVolume.
int cSoundPlayer::GetSFXVolume()
{
    return _globals.mOptionsRecon->GetSFXVolume();
}

// 0x24A5D8. Wii: GetMusicVolume.
int cSoundPlayer::GetMusicVolume()
{
    return _globals.mOptionsRecon->GetMusicVolume();
}

// 0x24A5E8. Wii: SetOldFXVolume, the effects and the voices together.
void cSoundPlayer::SetOldFXVolume(int volume)
{
    _globals.mOptionsRecon->mSFXVolume = volume;
    if (mInitialized && mEnabled) {
        g_pBoxX->Event(0x25, volume, 0, 0, 0.0f, false);
        g_pBoxX->Event(0x27, volume, 0, 0, 0.0f, false);
    }
}

// 0x24A680.
void cSoundPlayer::SetMusicVolume(int volume)
{
    _globals.mOptionsRecon->mMusicVolume = volume;
    if (mInitialized && mEnabled)
        g_pBoxX->Event(0x26, volume, 0, 0, 0.0f, false);
}

// 0x24A6D8. Wii: SetSFXVolume.
void cSoundPlayer::SetSFXVolume(int volume)
{
    _globals.mOptionsRecon->mSFXVolume = volume;
    if (mInitialized && mEnabled)
        g_pBoxX->Event(0x2b, volume, 0, 0, 0.0f, false);
}

// 0x24A730.
void cSoundPlayer::SetVOXVolume(int volume)
{
    _globals.mOptionsRecon->mVoiceVolume = volume;
    if (mInitialized && mEnabled)
        g_pBoxX->Event(0x27, volume, 0, 0, 0.0f, false);
}

// 0x24A788.
void cSoundPlayer::SetAmbientVolume(int volume)
{
    _globals.mOptionsRecon->mAmbientVolume = volume;
    if (mInitialized && mEnabled)
        g_pBoxX->Event(0x2c, volume, 0, 0, 0.0f, false);
}

// 0x1EEF38. Wii: KillSourceEvent. Drops the source's queued plays up to the one Update is at.
void cSoundPlayer::KillSourceEvent(int source)
{
    Queue::iterator i;
    Queue::iterator next = mQueue.begin();
    i = next;
    while (i != mCurrent && i != mQueue.end()) {
        ++next;
        if ((*i).mSource == source) {
            g_soundeventman.DelRefAsync((*i).mEventID, (EResourceManager::DelRefMode)1);
            mQueue.erase(i);
        }
        i = next;
    }
    mCurrent = mQueue.end();
}

// 0x1EF118. Wii: Update. Plays each queued event whose resource has arrived, then runs the
// mixer and the sound system.
void cSoundPlayer::Update()
{
    Queue::iterator i;
    Queue::iterator next = mQueue.begin();
    i = next;
    while (i != mQueue.end()) {
        ++next;
        ERSoundEvent *event = (ERSoundEvent *)g_soundeventman.GetRef((*i).mEventID);
        if (event) {
            mCurrent = next;
            f32 time = (*i).mTime;
            int source = (*i).mSource;
            bool looped = (*i).mLooped;
            f32 delay = ((*i).mVolume + 400) * 0.001f;
            mQueue.erase(i);
            g_pBoxX->MappedEvent(event, source, time + delay, looped);
            event->DelRef();
        }
        i = next;
    }
    if (mInitialized && mEnabled) {
        g_pBoxX->UpdateModeManager();
        if (!mPaused) {
            g_pBoxX->Update(0);
            mSndSys->Update();
        }
    }
}

// Only the switch that Initialize reads. Wii: the global is pEORCheats; the class name is ours.
class EORCheats {
public:
    u8 pad_0x0[0x234];
    int mSound; // 0x234  0: no sound system, and the music stops. Name ours.
};

// Wii: g_pSndSys.
extern cIGZSndSys *g_pSndSys; // 0x5108F4

// 0x1EEDE8. Wii: Initialize.
void cSoundPlayer::Initialize()
{
    if (!mInitialized) {
        if (!Globs::pEORCheats->mSound) {
            _pActualAudio->StopMusic();
            return;
        }
        mSndSys = g_pSndSys = cIGZSndSys::CreateInstance();
        mSndSys->Initialize();
        if (!mInitialized && mSndSys) {
            mEnabled = true;
            g_pBoxX = new cBoxX;
            g_pBoxX->Init();
            mInitialized = true;
        }
    }
}

void cSoundPlayer::EnableSound(bool enable)
{
    if (mInitialized && mEnabled)
        g_pBoxX->Event(0x22, enable, 0, 0, 0.0f, false);
}
