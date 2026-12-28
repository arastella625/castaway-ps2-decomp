#include "game/simulator/core/SyncAudio.h"

#include "common/EGlobal.h"
#include "engine/core/EAudio.h"
#include "engine/manager/EAudioSampleManager.h"
#include "game/simulator/core/cGZSnd.h"
#include "game/ui/core/OptionsRecon.h"

inline void SyncSoundChannel::Release()
{
    if (mPlaying) {
        _pActualAudio->UnbindVoice(mVoice);
        mPlaying = false;
    }
    _pActualAudio->FreeVoice(mVoice);
    mVoice = 0;
    mLeft = 1.0f;
    mRight = 1.0f;
}

// 0x100100
SyncAudio::SyncAudio()
{
    EMutexLock lock(&mMutex);
    ClearEdithTrackingData();
    ClearCommandQueue();
}

// 0x102378
SyncAudio::~SyncAudio()
{
    CleanUpAllChannelsAndSamples();
}

// 0x1001F8. The first pair of voices that are both free, once the audio has given two.
// Not matched: 3 of 90 words. The game enters the loop with a branch past the first test of
// result; here the first pass falls through it. Everything after lines up. Tried: the test in
// the for's condition (either order), as a break, a goto and a continue, and a loop on result
// with the count as the break; a condition of both moves the test to the end (69 words).
#ifdef NON_MATCHING
int SyncAudio::ReserveSoundChannel()
{
    EMutexLock lock(&mMutex);
    int result = -1;
    // BUG: twelve pairs, but there are only twelve voices.
    int i = 0;
    do {
        if (result != -1)
            break;
        SyncSoundChannel &first = mChannels[i * 2];
        SyncSoundChannel &second = mChannels[i * 2 + 1];
        if (!first.mVoice && !second.mVoice) {
            first.mVoice = _pActualAudio->AudioAllocVoice();
            second.mVoice = _pActualAudio->AudioAllocVoice();
            if (first.mVoice && second.mVoice) {
                result = i;
            } else {
                if (first.mVoice)
                    _pActualAudio->FreeVoice(first.mVoice);
                if (second.mVoice)
                    _pActualAudio->FreeVoice(second.mVoice);
            }
        }
        i++;
    } while (i < 12);
    return result;
}
#endif

// 0x100368. BUG: the second voice's half works on the first, so the second is never freed.
void SyncAudio::ReleaseSoundChannel(int channel)
{
    EMutexLock lock(&mMutex);
    if (channel >= 0 && channel <= 6) {
        SyncSoundChannel &first = mChannels[channel * 2];
        SyncSoundChannel &second = mChannels[channel * 2 + 1];
        if (first.mVoice)
            first.Release();
        if (second.mVoice)
            first.Release();
    }
}

// 0x1004C0. False when there is no room for the sample.
// Not matched: 2 of 68 words, the same missing branch into the loop as ReserveSoundChannel's.
#ifdef NON_MATCHING
bool SyncAudio::PreloadSyncSample(u32 sample)
{
    EMutexLock lock(&mMutex);
    bool result = false;
    if (!sample)
        return false;
    SyncSoundSample *entry = mSamples;
    int i = 0;
    do {
        if (result)
            break;
        if (!entry->mID) {
            entry->mID = sample;
            EResource *resource = _pAudiosampleman->AddRefAsync(sample);
            entry->mResource = 0;
            if (resource)
                entry->mResource = resource;
            result = true;
        }
        i++;
        entry++;
    } while (i < 12);
    return result;
}
#endif

// 0x1005D0. Every entry with the sample is given the resource once it is in memory.
bool SyncAudio::IsLoadedSyncSample(u32 sample)
{
    EMutexLock lock(&mMutex);
    SyncSoundSample *found = 0;
    int count = 0;
    int loaded = 0;
    EResource *resource = 0;
    for (int i = 0; i < 12; i++) {
        SyncSoundSample &entry = mSamples[i];
        if (entry.mID == sample) {
            found = &entry;
            count++;
            if (found->mResource) {
                resource = found->mResource;
                loaded++;
            }
        }
    }
    if (count > 0 && count == loaded)
        return true;
    if (!found)
        return false;
    if (!resource) {
        resource = _pAudiosampleman->GetRef(found->mID);
        if (!resource)
            return false;
    }
    SyncSoundSample *entry = mSamples;
    for (int i = 0; i < 12; i++, entry++) {
        if (entry->mID == sample)
            entry->mResource = resource;
    }
    return true;
}

// 0x100700
void SyncAudio::ClearCommandQueue()
{
    SyncAudioCommand *write = mQueues[0];
    SyncAudioCommand *read = mQueues[1];
    for (int i = 0; i < 6; i++) {
        mQueues[0][i].Clear();
        mQueues[1][i].Clear();
        mPending[i].Clear();
    }
    mWriteQueue = write;
    mReadQueue = read;
    field_0x2ac = 0;
    field_0x2b0 = 0;
    field_0x2a8 = 0;
    field_0x2b4 = 0;
    field_0x2cc = false;
    field_0x2c8 = false;
    field_0x2d4 = 0.0f;
}

// 0x100798. Wii's name; the locked PlaySyncSample is inlined on PS2.
void SyncAudio::ActuallyPlaySyncSample(u32 sample, int voice, f32 left, f32 right)
{
    if (!_globals.mEnableSound)
        return;
    SyncSoundChannel &channel = mChannels[voice];
    if (!channel.mVoice)
        return;
    SyncSoundSample *entry = mSamples;
    SyncSoundSample *found;
    int i = 0;
    bool loaded = false;
    do {
        found = entry;
        if (found->mID == sample && found->mResource)
            loaded = true;
        i++;
        entry++;
    } while (i < 12 && !loaded);
    if (!loaded)
        return;
    if (channel.mPlaying)
        _pActualAudio->UnbindVoice(channel.mVoice);
    _pActualAudio->AudioBindVoice(channel.mVoice, found->mID);
    channel.mPlaying = true;
    if (left >= 0.0f && left <= 1.0f)
        channel.mLeft = left;
    else
        channel.mLeft = 1.0f;
    if (right >= 0.0f && right <= 1.0f)
        channel.mRight = right;
    else
        channel.mRight = 1.0f;
    channel.mLeft = channel.mLeft * 0.1f * _globals.mOptionsRecon->GetSFXVolume();
    channel.mRight = channel.mRight * 0.1f * _globals.mOptionsRecon->GetSFXVolume();
    EVoiceDesc desc;
    desc.SetPlaying(true);
    desc.SetLeftVolume(channel.mLeft);
    desc.SetPitch(1.0f);
    desc.SetRightVolume(channel.mRight);
    _pActualAudio->SetVoiceState(channel.mVoice, desc);
}

// 0x1009D0
void SyncAudio::CleanUpAllChannelsAndSamples()
{
    EMutexLock lock(&mMutex);
    for (int i = 0; i < 12; i++) {
        if (mChannels[i].mVoice)
            mChannels[i].Release();
    }
    for (int i = 0; i < 12; i++) {
        SyncSoundSample &entry = mSamples[i];
        if (entry.mID) {
            _pAudiosampleman->DelRefAsync(entry.mID, 1);
            entry.mID = 0;
            entry.mResource = 0;
        }
    }
    ClearEdithTrackingData();
    ClearCommandQueue();
}

// 0x102488
void SyncAudio::ClearEdithTrackingData()
{
    for (int i = 0; i < 12; i++) {
        mEdithChannels[i].mOwner = 0;
        mEdithChannels[i].mChannel = -1;
    }
    for (int i = 0; i < 12; i++) {
        mEdithSamples[i].mLoaded = false;
        mEdithSamples[i].mRefCount = 0;
        mEdithSamples[i].mID = 0;
    }
    mErrorCode = 0;
}

// 0x1024E8. The code is cleared by reading it.
int SyncAudio::GetErrorCode()
{
    int code = mErrorCode;
    mErrorCode = 0;
    return code;
}

// Wii: UnloadSyncSample, inlined on PS2.
inline void SyncAudio::UnloadSyncSample(u32 sample)
{
    EMutexLock lock(&mMutex);
    SyncSoundSample *entry = mSamples;
    SyncSoundSample *found;
    int i = 0;
    bool present = false;
    u32 id;
    do {
        found = entry;
        id = mSamples[i].mID;
        i++;
        if (id == sample)
            present = true;
        entry++;
    } while (i < 12 && !present);
    if (present) {
        _pAudiosampleman->DelRefAsync(id, 1);
        found->mResource = 0;
        found->mID = 0;
    }
}

// 0x100B20. It needs a file of its own for its jump table once it matches.
// Not matched: 297 words for the game's 300, 234 of them in line. Four places differ: case 0
// reads the channel back from memory where this keeps it in a register; case 1's error 0x67
// has a stub of its own; case 3's blocks for a sample that has just loaded lie outside the
// loop; and the search in UnloadSyncSample counts i where this compares the pointer. Tried:
// the errors before and after each case's work, the Wii's doubled tests (below, for cases 3
// to 5), and entry pointers against indexes in the searches. Logic complete.
#ifdef NON_MATCHING
long SyncAudio::TrySyncAudio(s16 command, int sample, s16 owner, s16 &channel)
{
    int i;
    switch (command) {
    case 0: // reserve a channel
        if (owner) {
            for (i = 0; i < 12; i++) {
                if (!mEdithChannels[i].mOwner)
                    break;
            }
            if (i == 12) {
                mErrorCode = 0x65;
                return -1;
            }
            channel = ReserveSoundChannel();
            if (channel == -1) {
                mErrorCode = 0x65;
                return -1;
            }
            mEdithChannels[i].mChannel = channel;
            mEdithChannels[i].mOwner = owner;
            return 1;
        }
        mErrorCode = 0x33;
        return -1;
    case 1: // load a sample
        if (sample) {
            for (i = 0; i < 12; i++) {
                if (mEdithSamples[i].mID == sample) {
                    if (mEdithSamples[i].mRefCount > 0) {
                        mEdithSamples[i].mRefCount++;
                        return 1;
                    }
                    mEdithSamples[i].mID = 0;
                    break;
                }
            }
            for (i = 0; i < 12; i++) {
                if (!mEdithSamples[i].mID)
                    break;
            }
            if (i == 12) {
                mErrorCode = 0x66;
                return -1;
            }
            if (PreloadSyncSample(sample)) {
                mEdithSamples[i].mID = sample;
                mEdithSamples[i].mRefCount++;
                return 1;
            }
            return 0;
        }
        mErrorCode = 0x67;
        return -1;
    case 2: // is the sample loaded?
        for (i = 0; i < 12; i++) {
            if (mEdithSamples[i].mID == sample) {
                if (mEdithSamples[i].mLoaded)
                    return 1;
                if (IsLoadedSyncSample(sample)) {
                    mEdithSamples[i].mLoaded = true;
                    return 1;
                }
                return 0;
            }
        }
        mErrorCode = 0x69;
        return -1;
    case 3: // play it
        if (channel < 0) {
            if (channel < 0) {
                mErrorCode = 0x68;
                return -1;
            }
            return 0;
        }
        if (!sample) {
            if (!sample) {
                mErrorCode = 0x67;
                return -1;
            }
            return 0;
        }
        for (i = 0; i < 12; i++) {
            if (mEdithSamples[i].mID == sample) {
                if (!mEdithSamples[i].mLoaded) {
                    if (IsLoadedSyncSample(sample)) {
                        mEdithSamples[i].mLoaded = true;
                        break;
                    }
                    mErrorCode = 0x69;
                    return -1;
                }
                break;
            }
        }
        if (i == 12) {
            mErrorCode = 0x69;
            return -1;
        }
        f32 volume;
        volume = 1.0f;
        PlaySyncSample(sample, channel, volume, volume);
        return 1;
    case 4: // let a sample go
        if (!sample) {
            if (!sample) {
                mErrorCode = 0x67;
                return -1;
            }
            return 1;
        }
        for (i = 0; i < 12; i++) {
            if (mEdithSamples[i].mID == sample) {
                if (mEdithSamples[i].mRefCount > 0) {
                    mEdithSamples[i].mRefCount--;
                    if (mEdithSamples[i].mRefCount <= 0) {
                        UnloadSyncSample(sample);
                        mEdithSamples[i].mID = 0;
                        mEdithSamples[i].mLoaded = false;
                    }
                }
                return 1;
            }
        }
        return 1;
    case 5: // release a channel
        if (channel < 0) {
            if (channel < 0) {
                mErrorCode = 0x68;
                return -1;
            }
            return 1;
        }
        // BUG: only the first entry is looked at.
        if (mEdithChannels[0].mChannel == channel) {
            if (channel == -1)
                return 1;
            ReleaseSoundChannel(channel);
            mEdithChannels[0].mChannel = -1;
            mEdithChannels[0].mOwner = 0;
            break;
        }
        return 1;
    }
    return 1;
}
#endif
