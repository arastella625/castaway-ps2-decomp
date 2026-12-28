#include "game/simulator/core2/HitMan.h"
#include "engine/core/EClockMan.h"
#include "engine/resource/ERSoundEvent.h"
#include "game/simulator/core/cGZSnd.h"
#include "engine/core/EClockMan.h"
#include "engine/resource/ResourceTArray.h"
#include "common/eastl.h"

// Wii: core2's sound classes under cHitMan: control groups, sample patches, the channels that
// play them and the cache of tracks.

cHitControlGroup::cHitControlGroup(int id)
{
    mID = id;
    mVolume = 0x400;
}

void cHitMan::SetSequenceGroupTrackId(int group, ERSoundEvent *event)
{
    mGroupTracks[group + 10] = event;
}

cSamplePatch::cSamplePatch(const SndEvtHitPatch *patch, f32 a, bool b)
{
    field_0x0 = 0;
    mLooped = 0;
    mSnd = 0;
    mSampleID = patch->mSampleID;
    field_0x8 = patch->field_0x0;
    field_0x10 = a;
    field_0x14 = b;
}

cSamplePatch::~cSamplePatch()
{
    FreeSnd();
}

void cSamplePatch::SetLooped(int looped)
{
    mLooped = looped;
}

int cSamplePatch::FreeSnd()
{
    if (mSnd) {
        mSnd->Release();
        mSnd = 0;
    }
    return 1;
}

cSampleChannel *cSamplePatch::CreateChannel()
{
    return new cSampleChannel(this);
}

cSampleChannel::cSampleChannel(cSamplePatch *patch)
{
    mPatch = 0;
    mSnd = 0;
    SetChannelPatch(patch);
}

cSampleChannel::~cSampleChannel()
{
    Shutdown();
    mPatch = 0;
    mSnd = 0;
}

int cSampleChannel::SetVolume(int volume)
{
    if (mSnd)
        return mSnd->SetVolume(volume);
    return 0;
}

int cSampleChannel::Shutdown()
{
    NoteOff();
    return 1;
}

// A channel with no sound makes one from its patch first.
int cSampleChannel::SetPan(int pan)
{
    if (!mSnd)
        SetChannelPatch(mPatch);
    return mSnd->SetPan(pan);
}

int cSampleChannel::NoteOn()
{
    f32 now = _pClockMan->GetSec(&_sysclock);
    if (mSnd->GetTimeToPlayAt() < now)
        mSnd->SetTimeToPlayAt(now);
    mSnd->SetPosition(0);
    return mSnd->Play();
}

int cSampleChannel::NoteOff()
{
    if (mSnd) {
        mSnd->Release();
        mSnd = 0;
    }
    return 1;
}

bool cSampleChannel::IsPlaying()
{
    if (mSnd)
        return mSnd->IsPlaying();
    return false;
}

int cSampleChannel::Pause()
{
    if (mPatch) {
        cIGZSnd *snd = mPatch->TempGetSnd();
        if (snd)
            snd->Pause();
    }
    return 1;
}

int cSampleChannel::Unpause()
{
    if (mPatch) {
        cIGZSnd *snd = mPatch->TempGetSnd();
        if (snd)
            snd->Unpause();
    }
    return 1;
}

cSoundCache::cSoundCache()
{
    memset(mTracks, 0, sizeof(mTracks));
    field_0x100 = 0;
}

cSoundCache::~cSoundCache()
{
    Shutdown();
}

void cSoundCache::onTrackDelete(const cTrack *track)
{
    for (int i = 0; i < 0x40; i++) {
        if (mTracks[i] == track) {
            mTracks[i] = 0;
            break;
        }
    }
}

void cSoundCache::Shutdown()
{
    for (int i = 0; i < 0x40; i++) {
        if (mTracks[i]) {
            delete mTracks[i];
            mTracks[i] = 0;
        }
    }
}

// Wii: Pause. A track that isn't playing is only marked.
inline int cTrack::PauseInline()
{
    mPaused = 1;
    if (IsPlaying()) {
        if (mChannel)
            mChannel->Pause();
        g_pHitMan->RemoveFromUpdateList(this);
    }
    return 1;
}

int cTrack::Pause()
{
    return PauseInline();
}

inline int cTrack::KillInline()
{
    mPlaying = 0;
    NoteOff();
    EClock *clock = &_sysclock;
    SetPatch(0, _pClockMan->GetSec(clock));
    mReader = mEvent->field_0x2c;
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

inline int cTrack::GetControlGroupInline()
{
    return mEvent->field_0x16_e;
}

// -1 is every group.
void cSoundCache::PauseGroup(int group)
{
    for (int i = 0; i < 0x40; i++) {
        cTrack *track = mTracks[i];
        if (track && (group == -1 || (track->mEvent && track->GetControlGroupInline() == group)))
            mTracks[i]->PauseInline();
    }
}

#ifdef NON_MATCHING
// 3 of 66 words differ, at the inlined Unpause's channel: the game loads it straight into the
// argument register, ours loads it elsewhere and copies it in the branch's delay slot. Tried:
// the channel and g_pHitMan in locals, the track from the local or the array, the tests nested,
// split by continue and written as ?:, and an early return when the track isn't playing.
inline int cTrack::UnpauseInline()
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

void cSoundCache::UnpauseGroup(int group)
{
    for (int i = 0; i < 0x40; i++) {
        cTrack *track = mTracks[i];
        if (track && (group == -1 || (track->mEvent && track->GetControlGroupInline() == group)))
            mTracks[i]->UnpauseInline();
    }
}
#endif

void cSoundCache::KillAll()
{
    for (int i = 0; i < 0x40; i++) {
        if (mTracks[i])
            mTracks[i]->KillInline();
    }
}

// The event's track, or a new one in the next free slot when it may make one.
cTrack *cSoundCache::GetTrackObject(ERSoundEvent *event, bool create)
{
    int i;
    for (i = 0; i < 0x40; i++) {
        cTrack *track = mTracks[i];
        if (track && track->mEvent == event) {
            field_0x100 = (field_0x100 + 1) % 0x40;
            return mTracks[i];
        }
    }
    if (create) {
        for (i = 0; i < 0x40; i++) {
            if (mTracks[field_0x100] == 0) {
                if ((mTracks[field_0x100] = new cTrack(event)) != 0) {
                    cTrack *track = mTracks[field_0x100];
                    field_0x100 = (field_0x100 + 1) % 0x40;
                    return track;
                }
                break;
            }
            field_0x100 = (field_0x100 + 1) % 0x40;
        }
        printTrackList();
    }
    return 0;
}

bool cSoundCache::IsInMemory(const ERSoundEvent *event) const
{
    for (int i = 0; i < 0x40; i++) {
        if (mTracks[i] && mTracks[i]->mEvent == event)
            return true;
    }
    return false;
}

bool cSoundCache::IsInMemory(const cTrack *track) const
{
    return IsInMemory(track->mEvent);
}

// The printing is gone; its loop is left.
void cSoundCache::printTrackList()
{
    for (int i = 0; i < 0x40; i++) {
    }
}
