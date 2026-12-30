#include "game/simulator/core/cGZSnd.h"

#include "engine/resource/EResourceLoader.h"
#include "game/level/EResourceManager.h"
#include "common/EGlobal.h"
#include "common/eastl.h"
#include "engine/manager/EAudioSampleManager.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/ui/core/OptionsRecon.h"

// A word of the PS2 audio driver's block at 0x5938E0. Update leaves the music alone while it
// is set. Name ours.
extern int gAudioHold; // 0x594038

// 0x24B2B0. Wii: cGZSnd's constructor; the list insert is the Wii's addToList.
cGZSnd::cGZSnd()
{
    field_0x4 = 0.0f;
    mRefCount = 1;
    mVolume = 0x400;
    mPan = 0x200;
    field_0x3c = 0x400;
    _gzSndSys->addToList(this);
    field_0x30 = 1.0f;
    field_0x34 = 1.0f;
    mLoaded = false;
}

// 0x24B310. Wii: ~cGZSnd.
cGZSnd::~cGZSnd()
{
    reset();
    _gzSndSys->removeFromList(this);
    if (this == cGZSndSys::g_soundThatIsLoading)
        cGZSndSys::g_soundThatIsLoading = 0;
}

// 0x24B3C8.
u32 cGZSnd::Init()
{
    return 1;
}

// 0x24B3D0. Wii: Release. The last reference to a sound that is still playing keeps it alive
// with its volume at 0, to fade out.
u32 cGZSnd::Release()
{
    if (mRefCount == 1) {
        if (mVoice) {
            EVoiceDesc desc;
            _pActualAudio->GetVoiceState(mVoice, desc);
            if (desc.mPlaying) {
                mFadeSteps = 1;
                mVolume = 0;
                return --mRefCount;
            }
        }
        delete this;
        return 0;
    }
    return --mRefCount;
}

// 0x24B480.
u32 cGZSnd::AddRef()
{
    return ++mRefCount;
}

// 0x24B490. Wii: IsPlaying.
bool cGZSnd::IsPlaying()
{
    if (mVoice) {
        EVoiceDesc desc;
        _pActualAudio->GetVoiceState(mVoice, desc);
        return desc.mPlaying;
    }
    return field_0x14 || field_0x18 || this == cGZSndSys::g_soundThatIsLoading;
}

// 0x24B508. Wii: Stop.
int cGZSnd::Stop()
{
    if (mVoice) {
        EVoiceDesc desc;
        desc.SetPlaying(false);
        _pActualAudio->SetVoiceState(mVoice, desc);
        _pActualAudio->UnbindVoice(mVoice);
        _pActualAudio->FreeVoice(mVoice);
        mVoice = 0;
    }
    field_0x18 = false;
    return 1;
}

// 0x24B5A8. Wii: SyncPitchWithSimulate, the pitch at the simulator's speed.
void cGZSnd::SyncPitchWithSimulate(EVoiceDesc &desc)
{
    desc.SetPitch(gSimulator->GetSpeedMultiplier());
}

inline void cGZSnd::SyncPitchWithSimulateInline(EVoiceDesc &desc)
{
    desc.SetPitch(gSimulator->GetSpeedMultiplier());
}

// 0x24B5C8. Wii: Pause, pitch 0.
int cGZSnd::Pause()
{
    if (mVoice) {
        EVoiceDesc desc;
        desc.SetPitch(0.0f);
        _pActualAudio->SetVoiceState(mVoice, desc);
    }
    mPaused = true;
    return 1;
}

// 0x24B628. Wii: Unpause.
int cGZSnd::Unpause()
{
    if (mVoice) {
        EVoiceDesc desc;
        SyncPitchWithSimulateInline(desc);
        _pActualAudio->SetVoiceState(mVoice, desc);
    }
    mPaused = false;
    return 1;
}

// 0x24B698.
int cGZSnd::Load()
{
    return 1;
}

// 0x24B6A0.
int cGZSnd::Unload()
{
    return 1;
}

// 0x24B6A8.
int cGZSnd::GetVolume()
{
    return mVolume;
}

// 0x24B6B0. Wii: SetVolume.
int cGZSnd::SetVolume(int volume)
{
    if (volume != mVolume && mVoice)
        mFadeSteps = 1;
    return setVolume(volume);
}

// 0x24B6E8. Wii: FadeVolume. The time is at least 50; the Wii divides by a constant
// where the PS2 multiplies by 1/33.
int cGZSnd::FadeVolume(int a, int volume, u32 time)
{
    if (time <= 0x31)
        time = 0x32;
    mFadeSteps = (int)(time * (1.0f / 33.0f));
    setVolume(volume);
    return 1;
}

// 0x24B770.
int cGZSnd::GetPan()
{
    return mPan;
}

// 0x24B778. Wii: SetPan.
int cGZSnd::SetPan(int pan)
{
    if (pan != mPan) {
        mPan = pan;
        if (mVoice && !mFadeSteps) {
            EVoiceDesc desc;
            f32 left;
            f32 right;
            getLRVolume(mVolume, &left, &right);
            desc.SetVolume(left, right);
            SyncPitchWithSimulateInline(desc);
            _pActualAudio->SetVoiceState(mVoice, desc);
        }
    }
    return 1;
}

// 0x24B830. Wii: GetFrequency, 22050 Hz.
int cGZSnd::GetFrequency()
{
    return 22050;
}

// 0x24B838.
int cGZSnd::SetFrequency(int frequency)
{
    return 1;
}

// 0x24B840.
int cGZSnd::SetPosition(u32 position)
{
    return 1;
}

// 0x24B848. Wii: reset, which frees the voice and lets go of the sample.
void cGZSnd::reset()
{
    if (mVoice) {
        _pActualAudio->FreeVoice(mVoice);
        mVoice = 0;
    }
    if (mLoaded) {
        _pAudiosampleman->DelRefAsync(mSampleID, (EResourceManager::DelRefMode)1);
        mLoaded = false;
    }
}

// 0x24BA38. Wii: cGZMusic's constructor.
cGZMusic::cGZMusic()
{
    mRefCount = 1;
    mVolume = 0x400;
    field_0x24 = 0.0f;
    mPan = 0x200;
    mPlaying = false;
    mFadeSteps = 1;
    _gzSndSys->addToList(this);
}

// 0x24BA88. Wii: ~cGZMusic.
cGZMusic::~cGZMusic()
{
    reset();
    cGZSndSys *sys = _gzSndSys;
    sys->removeFromList(this);
    if (sys->mCurrentMusic == this)
        sys->mCurrentMusic = 0;
}

// 0x24BB38.
u32 cGZMusic::Init()
{
    return 1;
}

// 0x24BB40.
u32 cGZMusic::AddRef()
{
    return ++mRefCount;
}

// 0x24BB50. Wii: Release, which stops the stream with the last reference.
u32 cGZMusic::Release()
{
    if (mRefCount == 1) {
        Stop();
        delete this;
        return 0;
    }
    return --mRefCount;
}

// 0x24BBC0.
bool cGZMusic::IsPlaying()
{
    return mPlaying;
}

// 0x24BBC8. Wii: Stop.
int cGZMusic::Stop()
{
    if (_gzSndSys->mCurrentMusic == this) {
        if (mPlaying) {
            _gzSndSys->mFadeOutSteps = 1;
            _gzSndSys->field_0x14 = true;
            _gzSndSys->mCurrentMusic = 0;
        }
        _gzSndSys->mMusicPaused = false;
    }
    mPlaying = false;
    return 1;
}

// 0x24BC10. Wii: Pause.
int cGZMusic::Pause()
{
    if (_gzSndSys->mCurrentMusic == this) {
        _pActualAudio->PauseMusic();
        _gzSndSys->mMusicPaused = true;
    }
    return 1;
}

// 0x24BC70. Wii: Unpause.
int cGZMusic::Unpause()
{
    if (_gzSndSys->mCurrentMusic == this) {
        _pActualAudio->ResumeMusic();
        _gzSndSys->mMusicPaused = false;
    }
    return 1;
}

// 0x24BCC8.
int cGZMusic::Load()
{
    return 1;
}

// 0x24BCD0.
int cGZMusic::Unload()
{
    return 1;
}

// 0x24BCD8.
int cGZMusic::GetVolume()
{
    return mVolume;
}

// 0x24BCE0. Wii: SetVolume.
int cGZMusic::SetVolume(int volume)
{
    if (volume != mVolume)
        mFadeSteps = 1;
    return setVolume(volume);
}

// 0x24BD10. Wii: FadeVolume. The volume is clamped to 0 to 0x400 after setVolume has
// started from the first argument.
int cGZMusic::FadeVolume(int a, int volume, u32 time)
{
    mFadeSteps = 0;
    setVolume(a);
    if (volume < 0)
        mVolume = 0;
    else if (volume > 0x400)
        mVolume = 0x400;
    else
        mVolume = volume;
    mFadeSteps = (int)(time * (1.0f / 33.0f));
    return 1;
}

// 0x24BDC0. Always the middle.
int cGZMusic::GetPan()
{
    return 0x200;
}

// 0x24BDC8. Wii: SetPan, applied at once when nothing is fading.
int cGZMusic::SetPan(int pan)
{
    mPan = pan;
    cGZMusic *current = _gzSndSys->mCurrentMusic;
    if (current == this && !_gzSndSys->mFadeOutSteps && !current->mFadeSteps) {
        _pActualAudio->SetMusicVolume(current->getLRVolume());
        _pActualAudio->SetMusicPan(current->getPanSetting());
    }
    return 1;
}

// 0x24BE90.
int cGZMusic::GetFrequency()
{
    return 22050;
}

// 0x24BE98.
int cGZMusic::SetFrequency(int frequency)
{
    return 1;
}

// 0x24BEA0.
int cGZMusic::SetPosition(u32 position)
{
    return 1;
}

// 0x24BEA8. Wii: reset.
void cGZMusic::reset()
{
    cGZSndSys *sys = _gzSndSys;
    if (sys->mCurrentMusic == this) {
        mPlaying = false;
        sys->mCurrentMusic = 0;
        sys->mMusicPaused = false;
        _pActualAudio->StopMusic();
    }
}

// 0x24BEF8. Wii: getLRVolume, the volume from 0 to 1.
f32 cGZMusic::getLRVolume()
{
    return mVolume * (1.0f / 1024.0f);
}

// 0x24BF10. Wii: getPanSetting, the pan from -1 to 1.
f32 cGZMusic::getPanSetting()
{
    return (mPan - 0x200) * (1.0f / 512.0f);
}

// 0x24B048. Wii: CreateInstance.
cIGZSndSys *cIGZSndSys::CreateInstance()
{
    _gzSndSys = new cGZSndSys;
    return _gzSndSys;
}

// 0x24B0B0. Wii: the constructor.
cGZSndSys::cGZSndSys()
    : mSounds(0), mMusic(0), mCurrentMusic(0), mFadeOutSteps(1), field_0x14(false), mMusicPaused(false)
{
    g_soundThatIsLoading = 0;
}

// 0x24B0E8. Wii: ~cGZSndSys. The call to Update is direct, as a virtual call inside a
// destructor is.
cGZSndSys::~cGZSndSys()
{
    killDeadSounds();
    _gzSndSys = 0;
    mSounds = 0;
    mMusic = 0;
    unloadMusic();
    _pResLoader->FlushCommandQueue();
    Update();
}

// 0x24B180.
int cGZSndSys::Initialize()
{
    preloadMusic();
    return 1;
}

// 0x24B1A0. Wii: CreateSoundEffect.
cGZSnd *cGZSndSys::CreateSoundEffect(u32 id, f32 a, bool b)
{
    cGZSnd *sound = new cGZSnd;
    sound->mSampleID = id;
    sound->field_0x4 = a;
    sound->field_0x0 = b;
    return sound;
}

// 0x24B208. Wii: CreateAudioStream.
cGZMusic *cGZSndSys::CreateAudioStream(u32 id, bool b, f32 a)
{
    cGZMusic *music = new cGZMusic;
    music->mStreamID = id;
    music->field_0x14 = b;
    music->field_0x24 = a;
    music->field_0x0 = false;
    return music;
}

// 0x24B278. Wii: FreeUnusedSounds.
void cGZSndSys::FreeUnusedSounds()
{
    if (_gzSndSys)
        _gzSndSys->killDeadSounds();
}

// 0x24B2A0. Empty on PS2.
void cGZSndSys::preloadMusic()
{
}

// 0x24B2A8. Empty on PS2.
void cGZSndSys::unloadMusic()
{
}

// 0x24B8B0. Wii: getLRVolume. The pan law: the pan runs from -1 to 1 in half steps past the
// ends, where it folds back and the two sides take opposite signs (surround). The signs kept
// in field_0x30 and field_0x34 carry over from the last call.
void cGZSnd::getLRVolume(int volume, f32 *left, f32 *right)
{
    bool surround = false;
    *right = 1.0f;
    *left = 1.0f;
    f32 pan = (mPan - 0x200) * (1.0f / 512.0f);
    if (pan < -1.0f) {
        surround = true;
        pan = -2.0f - pan;
    } else if (pan > 1.0f) {
        surround = true;
        pan = 2.0f - pan;
    }
    if (pan >= 0.0f)
        *left -= pan;
    else
        *right += pan;
    f32 leftSign = field_0x30 < 0.0f ? -1.0f : 1.0f;
    f32 rightSign = field_0x34 < 0.0f ? -1.0f : 1.0f;
    bool opposite = leftSign * rightSign < 0.0f;
    if (surround != opposite) {
        if (*left <= *right)
            leftSign = -leftSign;
        else
            rightSign = -rightSign;
    }
    f32 scale = volume * (1.0f / 1024.0f);
    *left *= leftSign;
    *right *= rightSign;
    field_0x30 = *left;
    field_0x34 = *right;
    *left *= scale;
    *right *= scale;
}

// 0x1F4878. Wii: Play. The voice starts once the sample is loaded and its time has come;
// until then field_0x14 keeps the sound queued and Update tries again.
int cGZSnd::Play()
{
    field_0x18 = true;
    field_0x14 = false;
    if (!_pAudiosampleman->GetRef(mSampleID)) {
        field_0x14 = true;
        return 1;
    }
    if (field_0x4 > _sysclock.GetSec()) {
        field_0x14 = true;
        return 1;
    }
    if (!mVoice) {
        mVoice = _pActualAudio->AudioAllocVoice();
        if (mVoice)
            _pActualAudio->AudioBindVoice(mVoice, mSampleID);
    }
    if (mVoice) {
        EVoiceDesc desc;
        f32 left;
        f32 right;
        getLRVolume(field_0x3c, &left, &right);
        desc.SetPlaying(true);
        desc.SetVolume(left, right);
        SyncPitchWithSimulate(desc);
        if (mPaused)
            desc.SetPitch(0.0f);
        _pActualAudio->SetVoiceState(mVoice, desc);
    }
    return 1;
}

// 0x1F49E0. Wii: setVolume, applied at once unless a fade is running.
int cGZSnd::setVolume(int volume)
{
    if (volume < 0)
        mVolume = 0;
    else if (volume > 0x400)
        mVolume = 0x400;
    else
        mVolume = volume;
    if (field_0x3c != volume && !mFadeSteps) {
        if (mVoice) {
            EVoiceDesc desc;
            f32 left;
            f32 right;
            getLRVolume(mVolume, &left, &right);
            desc.SetVolume(left, right);
            SyncPitchWithSimulateInline(desc);
            _pActualAudio->SetVoiceState(mVoice, desc);
        }
        field_0x3c = mVolume;
    }
    return 1;
}

// 0x1F4AC0. Wii: Play. One stream plays at a time: this one only starts when there is no
// current stream, the music volume option isn't 0 and the last one has faded out.
int cGZMusic::Play()
{
    mPlaying = true;
    if (_gzSndSys->mMusicPaused)
        _gzSndSys->mCurrentMusic->Stop();
    if (!_gzSndSys->mCurrentMusic && _globals.mOptionsRecon->GetMusicVolume() && !_gzSndSys->mFadeOutSteps) {
        _gzSndSys->mCurrentMusic = this;
        EPMDesc desc(mStreamID, false);
        _pActualAudio->StopMusic();
        desc.mLoop = field_0x14;
        _pActualAudio->SetMusicVolume(0.0f);
        _pActualAudio->PlayMusic(desc);
        mFadeSteps = 1;
    }
    return 1;
}

// 0x1F4BD0. Wii: setVolume. The test against the playing volume compares 0 to 0x400 with
// 0 to 1, so only 0 and 1 can match.
int cGZMusic::setVolume(int volume)
{
    if (volume != _pActualAudio->GetMusicVolume()) {
        if (volume < 0)
            mVolume = 0;
        else if (volume > 0x400)
            mVolume = 0x400;
        else
            mVolume = volume;
        if (_gzSndSys->mCurrentMusic == this && !_gzSndSys->mFadeOutSteps && !mFadeSteps) {
            _pActualAudio->SetMusicVolume(getLRVolume());
            _pActualAudio->SetMusicPan(getPanSetting());
        }
    }
    return 1;
}

// 0x1F3E38. Wii: killDeadSounds, every sound whose last reference is gone.
void cGZSndSys::killDeadSounds()
{
    cGZSnd *sound = mSounds;
    eastl::vector<cGZSnd *, eastl::allocator> dead(static_cast<const eastl::allocator &>(eastl::allocator()));
    for (; sound; sound = sound->mNext) {
        if (!sound->mRefCount)
            dead.push_back(sound);
    }
    if (dead.size()) {
        cGZSnd **end = dead.end();
        for (cGZSnd **it = dead.begin(); it != end; ++it)
            delete *it;
    }
}

// 0x1F3F58. Wii: StartLoadingNextSound. Of the sounds waiting for a sample that isn't loaded,
// the most pressing starts loading: short samples (under 1,501 units of EstimateSampleLength's)
// and quiet ones wait less. One-shot sounds that are late and quiet are dropped, and so is the
// least pressing one once it is older than a limit that shrinks as more wait.
void cGZSndSys::StartLoadingNextSound()
{
    cGZSnd *best = 0;
    cGZSnd *worst = 0;
    int bestScore = 0;
    int worstScore = 9999999;
    int waiting = 0;
    f32 now = _sysclock.GetSec();
    cGZSnd *next;
    for (cGZSnd *sound = mSounds; sound; sound = next) {
        next = sound->mNext;
        if (!sound->field_0x14)
            continue;
        if (_pAudiosampleman->GetRef(sound->mSampleID))
            continue;
        int length = ((EAudioSampleManager *)_pAudiosampleman)->EstimateSampleLength(sound->mSampleID);
        if (!sound->field_0x0)
            waiting++;
        if (sound->field_0x0 && sound != g_soundThatIsLoading
            && (sound->field_0x4 < now - 0.2f || sound->mVolume < 10)) {
            sound->field_0x14 = false;
            sound->field_0x18 = false;
            continue;
        }
        if (sound != g_soundThatIsLoading && sound->mVolume < 2 && (u32)length < 600) {
            sound->field_0x14 = false;
            sound->field_0x18 = false;
            continue;
        }
        int score;
        if (length <= 1500 && sound->mVolume > 300)
            score = 1;
        else
            score = length > 1500;
        if (sound->field_0x0)
            score = 0;
        if (worstScore > score) {
            worst = sound;
            worstScore = score;
        }
        if (!best || bestScore < score) {
            best = sound;
            bestScore = score;
        }
    }
    if (worst) {
        f32 limit;
        if (waiting == 1)
            limit = 30.0f;
        else if (waiting < 9)
            limit = 4.0f - waiting * 0.4f;
        else
            limit = 0.2f;
        if (worst->field_0x4 < now - limit && worst != g_soundThatIsLoading) {
            worst->field_0x14 = false;
            worst->field_0x18 = false;
        }
    }
    if (best) {
        g_soundThatIsLoading = best;
        _pAudiosampleman->AddRefAsync(best->mSampleID);
        best->mLoaded = true;
    } else {
        g_soundThatIsLoading = 0;
    }
}

// 0x1F41F8. Wii: Update, once a frame: starts the sounds whose samples have arrived, steps
// the fades, deletes the sounds that are done, and moves the music from one stream to the next.
void cGZSndSys::Update()
{
    if (g_soundThatIsLoading) {
        if (_pAudiosampleman->GetRef(g_soundThatIsLoading->mSampleID))
            StartLoadingNextSound();
    } else {
        StartLoadingNextSound();
    }
    f32 now = _sysclock.GetSec();
    {
        cGZSnd *sound = mSounds;
        eastl::vector<cGZSnd *, eastl::allocator> dead(static_cast<const eastl::allocator &>(eastl::allocator()));
        s8 oldSpeed = mSpeed;
        mSpeed = GetSimulator()->GetSpeed();
        bool speedChanged = mSpeed != oldSpeed;
        for (; sound; sound = sound->mNext) {
            if (sound->field_0x14 && sound->field_0x18 && sound->field_0x4 <= now
                && _pAudiosampleman->GetRef(sound->mSampleID))
                sound->Play();
            if (!sound->mVoice)
                continue;
            if (sound->mFadeSteps == 0 && sound->mRefCount == 0) {
                dead.push_back(sound);
            } else if (sound->mFadeSteps != 0) {
                sound->mFadeSteps--;
                if (sound->mFadeSteps <= 0) {
                    sound->mFadeSteps = 0;
                    sound->setVolume(sound->mVolume);
                    if (sound->mRefCount == 0)
                        dead.push_back(sound);
                } else {
                    int change = sound->mVolume - sound->field_0x3c;
                    if (change == 0) {
                        sound->mFadeSteps = 0;
                        sound->setVolume(sound->mVolume);
                    } else {
                        if (change < 0)
                            change -= sound->mFadeSteps - 1;
                        else
                            change += sound->mFadeSteps - 1;
                        sound->field_0x3c += change / sound->mFadeSteps;
                        EVoiceDesc desc;
                        f32 left;
                        f32 right;
                        sound->getLRVolume(sound->field_0x3c, &left, &right);
                        desc.SetVolume(left, right);
                        sound->SyncPitchWithSimulate(desc);
                        _pActualAudio->SetVoiceState(sound->mVoice, desc);
                    }
                }
            }
            if (speedChanged) {
                EVoiceDesc desc;
                f32 left;
                f32 right;
                sound->getLRVolume(sound->field_0x3c, &left, &right);
                desc.SetVolume(left, right);
                sound->SyncPitchWithSimulate(desc);
                _pActualAudio->SetVoiceState(sound->mVoice, desc);
            }
        }
        if (dead.size()) {
            cGZSnd **end = dead.end();
            for (cGZSnd **it = dead.begin(); it != end; ++it)
                delete *it;
        }
    }
    if (mFadeOutSteps && (field_0x14 || mMusic)) {
        mFadeOutSteps--;
        if (mFadeOutSteps <= 0) {
            _pActualAudio->SetMusicVolume(0.0f);
            _pActualAudio->SetMusicPan(0.0f);
            _pActualAudio->StopMusic();
            mFadeOutSteps = 0;
            if (mCurrentMusic) {
                mCurrentMusic->FadeVolume(0, mCurrentMusic->mVolume, 0x32);
                mCurrentMusic->Play();
            }
        } else {
            f32 volume = _pActualAudio->GetMusicVolume() - (33.0f * 0.04f);
            if (volume < 0.0f)
                volume = 0.0f;
            _pActualAudio->SetMusicVolume(volume);
        }
    } else if (!gAudioHold) {
        for (cGZMusic *music = mMusic; music; music = music->mNext) {
            if (!music->mFadeSteps)
                continue;
            music->mFadeSteps--;
            if (music->mFadeSteps <= 0) {
                music->mFadeSteps = 0;
                music->setVolume(music->mVolume);
            } else if (music == mCurrentMusic) {
                f32 volume = _pActualAudio->GetMusicVolume();
                f32 target = music->mVolume * (1.0f / 1024.0f);
                if (volume > target) {
                    volume -= (33.0f * 0.04f);
                    if (volume < target)
                        volume = target;
                } else {
                    volume += (33.0f * 0.02f);
                    if (volume > target)
                        volume = target;
                }
                _pActualAudio->SetMusicVolume(volume);
            }
        }
        if (mCurrentMusic && !mMusicPaused && !_pActualAudio->IsPlayingMusic()) {
            mCurrentMusic->mPlaying = false;
            mCurrentMusic = 0;
        }
        if (!mCurrentMusic) {
            for (cGZMusic *music = mMusic; music; music = music->mNext) {
                if (music->mPlaying) {
                    music->mFadeSteps = 1;
                    music->Play();
                    break;
                }
            }
        }
    }
}
