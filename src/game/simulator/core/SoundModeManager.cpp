#include "game/simulator/core/SoundPlayer.h"

#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/core/EAudio.h"
#include "engine/manager/EAudioSampleManager.h"
#include "game/ESimsApp.h"
#include "game/level/EResource.h"
#include "game/GameData.h"
#include "game/simulator/core/AmbientScorePlayer.h"
#include "game/simulator/core/cGZSnd.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/HitMan.h"
#include "game/ui/core/OptionsRecon.h"

// The music of the modes: the front end's, four for build and buy, four for creating a family.
// Wii: literals in the three Start functions. Name ours.
extern const char *sMusicTracks[9]; // 0x492478
// Wii: sfx_vol, SetMode's static: the effects volume from before the loading screen.
extern int sSavedSFXVolume; // 0x492474

extern "C" int rand(); // 0x47DC18

// An option's volume, 0 to 10, as a control group's, 0 to 0x400.
#define GROUP_VOLUME(volume) ((volume) * 0x400 / 10)

// 0x246E48. Wii: cSoundModeManager's constructor.
cSoundModeManager::cSoundModeManager()
{
    mMode = 2;
    mFadingOutMusic = false;
    mFadingInMusic = false;
    mMusicFrames = 0;
    mFadingOutSFX = false;
    mFadingInSFX = false;
    mMusicVolume = 0.0f;
    mSFXFrames = 0;
    mLoadVoice = 0;
    mLoadSample = 0;
    mLoadSampleID = 0;
    field_0x2c = 0;
    field_0x30 = 1;
    mTrack = 0;
}

// 0x246E90. Wii: Pause.
void cSoundModeManager::Pause()
{
    if (mMode != 3) {
        _pActualAudio->PauseMusic();
        _pActualAudio->Flush(true);
    }
}

// 0x246EF0. Wii: Unpause.
void cSoundModeManager::Unpause()
{
    _pActualAudio->ResumeMusic();
    _pActualAudio->Flush(true);
}

// The fades start inline in this file's other functions, and out of line for other callers.
inline void cSoundModeManager::FadeOutMusicInline(u32 frames)
{
    mFadingOutMusic = true;
    mMusicFrames = frames;
}

inline void cSoundModeManager::FadeOutSFXInline(u32 frames)
{
    mFadingOutSFX = true;
    mSFXFrames = frames;
}

// 0x246F48.
void cSoundModeManager::FadeOutMusic(u32 frames)
{
    FadeOutMusicInline(frames);
}

// 0x246F58.
void cSoundModeManager::FadeOutSFX(u32 frames)
{
    FadeOutSFXInline(frames);
}

// 0x246F88. Plays a track by name at the music volume times the scale. The two Start functions
// below have it inline.
inline void StartMusicTrackInline(cSoundModeManager *manager, const char *name, f32 scale)
{
    manager->mFadingOutMusic = false;
    _pActualAudio->PlayMusic(EPMDesc(name, false));
    if (!manager->mFadingInMusic)
        _pActualAudio->SetMusicVolume(scale * _globals.mOptionsRecon->GetMusicVolume() * 0.1f);
}

void cSoundModeManager::StartMusicTrack(const char *name, f32 scale)
{
    StartMusicTrackInline(this, name, scale);
}

// 0x1EBAB0. Wii: SetMode. The loading screen plays the effects at the music's volume, and the
// mode after it puts their own back.
void cSoundModeManager::SetMode(int mode)
{
    if (mode != mMode) {
        if (mode == 3) {
            sSavedSFXVolume = GetSoundPlayer()->GetSFXVolume();
            int volume = GetSoundPlayer()->GetMusicVolume();
            GetSoundPlayer()->SetSFXVolume(volume);
        } else if (mMode == 3) {
            GetSoundPlayer()->SetSFXVolume(sSavedSFXVolume);
        }
        int old = mMode;
        mMode = mode;
        if (mode == 3 || mode == 1 || mode == 5) {
            if (mFadingOutMusic) {
                _pActualAudio->StopMusic();
                _pActualAudio->Flush(true);
                mFadingOutMusic = false;
            } else if (old == 6 && mMode == 1) {
                FadeOutMusicInline(60);
            }
        } else {
            FadeOutMusicInline(60);
        }
    }
}

// 0x1EBBD8. Wii: UpdateMusicVolume, a step of the music's fade, or the option's volume when it
// has changed.
void cSoundModeManager::UpdateMusicVolume()
{
    if (!_pActualAudio->IsPlayingMusic())
        return;
    if (mFadingOutMusic) {
        f32 volume = _pActualAudio->GetMusicVolume();
        if (mMusicVolume != 0.0f)
            volume = mMusicVolume;
        volume -= mMusicFrames / 1024.0f;
        if (volume <= 0.0f) {
            mMusicVolume = 0.0f;
            mFadingOutMusic = false;
            _pActualAudio->StopMusic();
            _pActualAudio->Flush(true);
        } else {
            _pActualAudio->SetMusicVolume(volume);
            mMusicVolume = volume;
        }
    } else if (mFadingInMusic) {
        f32 volume = _pActualAudio->GetMusicVolume();
        if (mMusicVolume != 0.0f)
            volume = mMusicVolume;
        volume += mMusicFrames / 1024.0f;
        int option = _globals.mOptionsRecon->GetMusicVolume();
        if (volume >= option * 0.1f) {
            mMusicVolume = 0.0f;
            mFadingInMusic = false;
            // BUG: 1024 times the volume the fade was going to.
            _pActualAudio->SetMusicVolume(option * 0x400 * 0.1f);
        } else {
            mMusicVolume = volume;
            _pActualAudio->SetMusicVolume(volume);
        }
    } else {
        int volume = GROUP_VOLUME(_globals.mOptionsRecon->GetMusicVolume());
        if (g_pHitMan->ControlGroup(2)->Volume() != volume) {
            g_pHitMan->ControlGroup(2)->SetVolume(volume);
            switch (mMode) {
            case 2:
                _pActualAudio->SetMusicVolume(volume * (0.5f / 1024.0f));
                break;
            case 4:
                _pActualAudio->SetMusicVolume(volume * (0.65f / 1024.0f));
                break;
            default:
                _pActualAudio->SetMusicVolume(volume / 1024.0f);
                break;
            }
        }
    }
}

// 0x1EBF28. Wii: UpdateSFXVolume, the same for the effects, the voices and the ambient score.
void cSoundModeManager::UpdateSFXVolume()
{
    int sfx = g_pHitMan->ControlGroup(1)->Volume();
    int voice = g_pHitMan->ControlGroup(3)->Volume();
    int ambient = g_pBoxX->GetAmbientScoreVolume();
    bool changed = false;
    if (mFadingOutSFX) {
        sfx -= mSFXFrames;
        if (sfx <= 0)
            sfx = 0;
        voice -= mSFXFrames;
        if (voice <= 0)
            voice = 0;
        ambient -= mSFXFrames;
        if (ambient <= 0)
            ambient = 0;
        // BUG: the voices twice and not the effects, so a longer effects fade is cut off.
        if (voice + voice + ambient <= 0) {
            mFadingOutSFX = false;
            g_pBoxX->Event(0x14, 0, 0, 0, 0.0f, false);
        }
        changed = true;
    } else if (mFadingInSFX) {
        int done = 0;
        sfx += mSFXFrames;
        if (sfx >= GROUP_VOLUME(_globals.mOptionsRecon->GetSFXVolume())) {
            sfx = GROUP_VOLUME(_globals.mOptionsRecon->GetSFXVolume());
            done |= 1;
        }
        voice += mSFXFrames;
        if (voice >= GROUP_VOLUME(_globals.mOptionsRecon->GetVoiceVolume())) {
            voice = GROUP_VOLUME(_globals.mOptionsRecon->GetVoiceVolume());
            done |= 2;
        }
        ambient += mSFXFrames;
        if (ambient >= GROUP_VOLUME(_globals.mOptionsRecon->GetAmbientVolume())) {
            ambient = GROUP_VOLUME(_globals.mOptionsRecon->GetAmbientVolume());
            done |= 4;
        }
        if (done == 7)
            mFadingInSFX = false;
        changed = true;
    } else {
        if (sfx != GROUP_VOLUME(_globals.mOptionsRecon->GetSFXVolume())) {
            sfx = GROUP_VOLUME(_globals.mOptionsRecon->GetSFXVolume());
            changed = true;
        }
        if (voice != GROUP_VOLUME(_globals.mOptionsRecon->GetVoiceVolume())) {
            voice = GROUP_VOLUME(_globals.mOptionsRecon->GetVoiceVolume());
            changed = true;
        }
        if (ambient != GROUP_VOLUME(_globals.mOptionsRecon->GetAmbientVolume())) {
            ambient = GROUP_VOLUME(_globals.mOptionsRecon->GetAmbientVolume());
            changed = true;
        }
    }
    if (changed) {
        g_pHitMan->ControlGroup(1)->SetVolume(sfx);
        g_pHitMan->ControlGroup(3)->SetVolume(voice);
        g_pBoxX->SetAmbientScoreVolume(ambient);
    }
}

// 0x1EC1E8. Wii: UpdateLoadMusic. While loading, and once no movie has the audio, one of ten
// loops plays on a voice of its own, at the effects' volume; any other mode frees it.
void cSoundModeManager::UpdateLoadMusic()
{
    if (mMode == 3 && !_app.IsMovieStarting() && !_app.IsMoviePlaying()) {
        if (!mLoadVoice) {
            if (_pActualAudio->IsPlayingMusic()) {
                FadeOutMusicInline(0x30);
                FadeOutSFXInline(0x30);
            }
            mLoadVoice = _pActualAudio->AudioAllocVoice();
            if (mLoadVoice && !mLoadSampleID) {
                char name[0x40];
                const char *base = "music_load_lottrans_loop";
                int track = rand() / 4 % 10 + 1;
                Sprintf(name, "%s%d", base, track);
                mLoadSampleID = EResourceManager::CalcId(name, true);
                _pAudiosampleman->AddRefAsync(mLoadSampleID);
            }
        } else if (!mLoadSample) {
            mLoadSample = _pAudiosampleman->GetRef(mLoadSampleID);
            if (mLoadSample) {
                _pActualAudio->AudioBindVoice(mLoadVoice, mLoadSampleID);
                mLoadSampleID = 0;
                EVoiceDesc desc;
                desc.SetLeftVolume(g_pHitMan->ControlGroup(1)->Volume() / 1024.0f);
                desc.SetRightVolume(g_pHitMan->ControlGroup(1)->Volume() / 1024.0f);
                desc.SetPlaying(true);
                _pActualAudio->SetVoiceState(mLoadVoice, desc);
            }
        }
    } else {
        if (mLoadVoice) {
            _pActualAudio->UnbindVoice(mLoadVoice);
            _pActualAudio->FreeVoice(mLoadVoice);
            mLoadVoice = 0;
        }
        if (mLoadSample) {
            mLoadSample->DelRef();
            mLoadSample = 0;
        } else if (mLoadSampleID) {
            _pAudiosampleman->DelRefAsync(mLoadSampleID, (EResourceManager::DelRefMode)1);
            mLoadSampleID = 0;
        }
    }
}

// 0x1EC498. Wii: StartBuildBuyMusic. The four tracks in turn, from the first or the second.
void cSoundModeManager::StartBuildBuyMusic()
{
    if (mTrack < 1 || mTrack > 4)
        mTrack = (_framecount & 1) + 1;
    else if (++mTrack > 4)
        mTrack = 1;
    StartMusicTrackInline(this, sMusicTracks[mTrack], 1.0f);
}

// 0x1EC5A8. Wii: StartCASMusic, the same with the next four.
void cSoundModeManager::StartCASMusic()
{
    if (mTrack < 5 || mTrack > 8)
        mTrack = (_framecount & 1) + 5;
    else if (++mTrack > 8)
        mTrack = 5;
    StartMusicTrackInline(this, sMusicTracks[mTrack], 1.0f);
}

// 0x1EC6B8. Wii: Update.
void cSoundModeManager::Update()
{
    if (!_gd.mDrawTopmost)
        return;
    if (GetSoundPlayer() && GetSoundPlayer()->IsPaused() && mMode != 6)
        return;
    UpdateMusicVolume();
    UpdateSFXVolume();
    UpdateLoadMusic();
    if (mMode == 5) {
        if (_pActualAudio->IsPlayingMusic())
            _pActualAudio->StopMusic();
    } else if (_globals.mOptionsRecon->GetMusicVolume() && !_pActualAudio->IsPlayingMusic()) {
        mFadingInMusic = false;
        mFadingOutMusic = false;
        mMusicVolume = 0.0f;
        switch (mMode) {
        case 1:
            break;
        case 2:
            StartMusicTrack(sMusicTracks[0], 0.5f);
            break;
        case 4:
            StartCASMusic();
            break;
        case 6:
            StartBuildBuyMusic();
            break;
        }
    }
}
