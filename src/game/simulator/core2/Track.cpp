#include "game/simulator/core2/HitMan.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/core/EClockMan.h"
#include "engine/resource/ERSoundEvent.h"
#include "game/simulator/core/cGZSnd.h"
#include "game/simulator/utility/Random.h"
#include "game/ui/core/OptionsRecon.h"

// Wii: cTrack, one playing sound. Its event's flags say how it ends and what its arguments are.

// Wii: StartPos, the event's track data.
inline void *cTrack::StartPos()
{
    return mEvent->field_0x2c;
}

// 0x1DB780. Wii: the destructor.
cTrack::~cTrack()
{
    OnEndPlaying();
    if (mChannel) {
        mChannel->Shutdown();
        delete mChannel;
        mChannel = 0;
    }
    g_pHitMan->GetSoundCache()->onTrackDelete(this);
    if (mEvent) {
        mEvent->DelRef();
        mEvent = 0;
    }
}

// 0x1DB838. Wii: OnEndPlaying. Sends register 0x11 when the event asks for it; true unless the
// event's bit 23 keeps the track.
int cTrack::OnEndPlaying()
{
    if (mEvent->field_0x18_b & 1)
        SetRegister(0x11, 0);
    if (mEvent->field_0x16_c)
        return 0;
    return 1;
}

// 0x1DB8F0. Wii: Unpause. Its time starts again from now.
int cTrack::Unpause()
{
    mPaused = 0;
    if (IsPlaying()) {
        if (mChannel)
            mChannel->Unpause();
        mStartCount = g_pHitMan->Timer()->GetElapsedTime();
        g_pHitMan->AddToUpdateList(this);
    }
    return 1;
}

// 0x1DB990. Wii: Stop. A sound that can be heard fades out through its registers.
int cTrack::Stop()
{
    if (!IsPlaying())
        return 1;
    if (mChannel && mChannel->IsPlaying()) {
        SetRegister(0xf, 0);
        SetRegister(0xe, 9);
        SetRegister(0x10, 100);
        field_0x84 = 1;
        SetRegister(0xc, 1);
        return 1;
    }
    Kill();
    return 1;
}

// 0x1DBA30. Wii: Kill.
int cTrack::Kill()
{
    mPlaying = 0;
    NoteOff();
    SetPatch(0, _pClockMan->GetSec(&_sysclock));
    mReader = StartPos();
    mStartCount = 0;
    g_pHitMan->RemoveFromUpdateList(this);
    g_pHitMan->DuckMapSetSndobPri(this, 0);
    memset(mRegisters, 0, sizeof(mRegisters));
    field_0x80 = 0;
    field_0x88 = 0;
    field_0x8c = 0;
    field_0x90 = 0;
    field_0x84 = 0;
    return 1;
}

// 0x1DBB90. Wii: SetCompareFlags, for the track commands that branch on a comparison.
void cTrack::SetCompareFlags(int a, int b)
{
    mEqual = a == b;
    mGreater = a > b;
    mLess = a < b;
}

// 0x1DBBB0. Wii: NoteOn. A track with nothing to play is killed.
int cTrack::NoteOn()
{
    if (!mChannel || !mPatch) {
        Kill();
        return 0;
    }
    int result = mChannel->NoteOn();
    UpdateVolPan();
    return result;
}

// 0x1DBC18. Wii: SetPatch.
int cTrack::SetPatch(const SndEvtHitPatch *patch, f32 a)
{
    if (mPatch) {
        NoteOff();
        delete mPatch;
        mPatch = 0;
    }
    if (mChannel) {
        mChannel->Shutdown();
        delete mChannel;
        mChannel = 0;
    }
    if (patch) {
        mPatch = new cSamplePatch(patch, a, field_0x44);
        if (!mPatch)
            return 0;
        mPatch->SetLooped(mEvent->field_0x16_c);
        mChannel = mPatch->CreateChannel();
        UpdateVolPan();
    }
    return 1;
}

// 0x1DBD08. Wii: NoteOff.
int cTrack::NoteOff()
{
    if (mChannel)
        return mChannel->NoteOff();
    return 1;
}

// 0x1DBD30. Wii: SetVolume.
int cTrack::SetVolume(int volume)
{
    return SetRegister(9, volume);
}

// 0x1DBD50. Wii: SetPan.
int cTrack::SetPan(int pan)
{
    return SetRegister(10, pan);
}

// 0x1DBD70. Wii: UpdateVolPan. Passes the current volume and the pan to the channel.
int cTrack::UpdateVolPan()
{
    if (mChannel) {
        mChannel->SetVolume(CalculateCurrentVolume());
        mChannel->SetPan(mPan);
    }
    return 1;
}

// 0x1DBDC0 and 0x1DBDD0. Wii: GetMinRange and GetMaxRange.
u8 cTrack::GetMinRange()
{
    return mEvent->field_0x1b;
}

u8 cTrack::GetMaxRange()
{
    return mEvent->field_0x1c;
}

// 0x1DBDF8. Wii: GetArgsType.
int cTrack::GetArgsType()
{
    return mEvent->field_0x16_b;
}

// 0x1DBDE0. Wii: GetControlGroup, which group's volume the sound follows.
int cTrack::GetControlGroup()
{
    return mEvent->field_0x16_e;
}

// 0x1A39B0. Wii: the constructor.
cTrack::cTrack(ERSoundEvent *event)
    : mPatch(0), mStartCount(0), mPlaying(0), mPaused(0), field_0x48(-1), mChannel(0),
      field_0x74(0x400), mPan(0x200), field_0x7c(0), field_0x80(0), field_0x84(0), field_0x88(0),
      field_0x8c(0), field_0x90(0)
{
    field_0x8 = 0;
    field_0x4 = 0;
    memset(mRegisters, 0, sizeof(mRegisters));
    event->AddRef();
    mEvent = event;
    field_0x4c = 0.0f;
    mHit = 0;
    mPatch = 0;
    if (mEvent->mHits.GetCount() > 0)
        mHit = &mEvent->mHits[0];
    if (mHit && mHit->GetCount() > 0)
        field_0x7c = (int)&(*mHit)[0];
}

// Slides register field_0x88 towards field_0x8c, field_0x90 a tick, then runs the track's
// commands that are due.
void cTrack::HandleTimerCallback()
{
    if (mPlaying && !mPaused) {
        if (field_0x80) {
            int value = RegisterVal(field_0x88);
            if (field_0x90 == 0)
                field_0x80 = 0;
            bool down = field_0x90 <= 0;
            if ((value < field_0x8c) ^ !down)
                field_0x90 = -field_0x90;
            value += field_0x90;
            bool done = false;
            if ((field_0x90 > 0 && value > field_0x8c) || (field_0x90 < 0 && value < field_0x8c))
                done = true;
            if (done) {
                value = field_0x8c;
                field_0x80 = 0;
            }
            SetRegister(field_0x88, value);
        }
        if (field_0x84 && field_0x80) {
            Kill();
            field_0x84 = 0;
        } else {
            int elapsed = g_pHitMan->Timer()->GetElapsedTime();
            if (elapsed < 0)
                HandleTrackFlowError();
            int count = 0;
            while (mStartCount && (u32)elapsed >= (u32)mStartCount) {
                if (mStartCount < 0)
                    HandleTrackFlowError();
                DoCommand();
                int commands = count++;
                if (commands > 100)
                    HandleTrackFlowError();
            }
        }
    }
}

extern f32 g_musicMinVolume; // 0x4922FC  Wii's name

// The event's volume, the track's and its group's, each out of 0x400. Music keeps a tenth of
// its option's volume, and a sound under its group's ducking priority is halved or silenced.
int cTrack::CalculateCurrentVolume()
{
    int volume = mEvent->field_0x14 * field_0x74 / 1024;
    int group = GetControlGroup();
    if (group)
        volume = volume * g_pHitMan->ControlGroup(group)->Volume() / 1024;
    if (group == 2) {
        int least = (int)(g_musicMinVolume * ((s8)_globals.mOptionsRecon->mMusicVolume * 1024.0f) * 0.1f);
        if (volume < least)
            volume = least;
    }
    if ((group == 1 && mEvent->field_0x16_d < s_maxSfxDuckPri)
        || (group == 2 && mEvent->field_0x16_d < s_maxMusicDuckPri)
        || (group == 3 && mEvent->field_0x16_d < s_maxVoxDuckPri)) {
        if (s_superDuckEnabled)
            volume = 0;
        else
            volume /= 2;
    }
    return volume;
}

extern cIGZSndSys *g_pSndSys; // 0x5108F4  Wii's name

inline void cSamplePatch::CreateSnd()
{
    if (mSampleID)
        mSnd = g_pSndSys->CreateSoundEffect(mSampleID, field_0x10, field_0x14);
    else
        mSnd = g_pSndSys->CreateAudioStream(field_0x8, mLooped == 2, field_0x10);
}

int cSampleChannel::SetChannelPatch(cSamplePatch *patch)
{
    mPatch = patch;
    if (mSnd) {
        mSnd->Release();
        mSnd = 0;
    }
    mSnd = patch->TempGetSnd();
    if (!mSnd) {
        patch->CreateSnd();
        mSnd = patch->TempGetSnd();
    }
    mSnd->SetTimeToPlayAt(patch->field_0x10);
    mSnd->field_0x0 = patch->field_0x14;
    mSnd->AddRef();
    return 1;
}

// Wii: OnStartPlaying, inlined on PS2. False when the event's chance says no this time.
inline int cTrack::OnStartPlaying()
{
    if (mEvent->field_0x18_a < 100) {
        if (mEvent->field_0x18_a == 0)
            return 0;
        if ((int)SRand(100) >= (int)mEvent->field_0x18_a)
            return 0;
    }
    if (mEvent->field_0x18_b & 1) {
        if (mEvent->field_0x16_d > 1)
            SetRegister(0x11, mEvent->field_0x16_d - 1);
    }
    return 1;
}

// Starts the track, or lets it go on when it is paused. The arguments go in registers 1 to 3.
int cTrack::PlayPause(int a, int b, int c, f32 d)
{
    field_0x4c = d;
    if (mPlaying) {
        if (mEvent->field_0x16_f)
            return 1;
    }
    if (mPlaying && mPaused) {
        mPaused = 1;
        return Unpause();
    }
    int id = GetControlGroup();
    if (id != 2) {
        cHitControlGroup *group = g_pHitMan->ControlGroup(id);
        if (group && group->Volume() == 0)
            return 1;
    }
    memset(mRegisters, 0, sizeof(mRegisters));
    field_0x80 = 0;
    field_0x88 = 0;
    field_0x8c = 0;
    field_0x90 = 0;
    field_0x84 = 0;
    mPan = c;
    SetRegister(1, a);
    SetRegister(2, b);
    SetRegister(3, c);
    mPaused = 0;
    SetRegister(9, b);
    u32 type = mEvent->field_0x16_b;
    if (type != 0) {
        if (type < 3)
            field_0x4 = a; // Wii: SetInstanceId
    }
    if (!OnStartPlaying())
        return 1;
    SetPatch((const SndEvtHitPatch *)field_0x7c, d);
    UpdateVolPan();
    mReader = StartPos();
    mReader2 = mReader;
    mStartCount = g_pHitMan->Timer()->GetElapsedTime();
    mPlaying = 1;
    Pause();
    return 1;
}
