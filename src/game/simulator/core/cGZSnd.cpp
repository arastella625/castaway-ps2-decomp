#include "game/simulator/core/cGZSnd.h"

#include "engine/resource/EResourceLoader.h"
#include "game/level/EResourceManager.h"
#include "game/simulator/core/Lot.h"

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
            _gzSndSys->field_0x10 = true;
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
    if (current == this && !_gzSndSys->field_0x10 && !current->mFadeSteps) {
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
