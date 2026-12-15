#include "game/ui/core/UIAUDIO.h"
#include "common/EGlobal.h"
#include "engine/core/EAudio.h"
#include "game/level/EResourceManager.h"

// Wii: _pAudiosampleman, the resource manager for sound samples.
extern EResourceManager *_pAudiosampleman; // 0x596FF0

UIAUDIO::UIAUDIO()
{
    mHead = 0;
    mTail = 0;
    mFree = 0;
    mCurrent = 0;
    MakeRecords(70);
    for (int i = 0; i < 5; i++) {
        mVoices[i] = 0;
        mVoices[i] = _pActualAudio->AudioAllocVoice();
        mSamples[i] = 0;
        mSampleIds[i] = 0;
        mVolumes[i] = 0;
        field_0x60[i] = 0;
        mPlaying[i] = 0;
    }
}

// Takes the five voices in turn, and frees the next one for the sound after.
void UIAUDIO::PlaySound(u32 sound)
{
    if (_globals.mEnableSound && mVoices[mCurrent]) {
        if (mSampleIds[mCurrent]) {
            _pAudiosampleman->DelRefAsync(mSampleIds[mCurrent], 1);
            mSamples[mCurrent] = 0;
        }
        mSampleIds[mCurrent] = sound;
        _pAudiosampleman->AddRefAsync(mSampleIds[mCurrent]);
        UpdateAudioLoad(mCurrent);
        mCurrent = mCurrent + 1 > 4 ? 0 : mCurrent + 1;
        StopSound(mCurrent);
    }
}

UIAUDIO::~UIAUDIO()
{
    DeleteRecords();
    for (int i = 0; i < 5; i++) {
        if (mVoices[i]) {
            StopSound(i);
            _pActualAudio->FreeVoice(mVoices[i]);
            mVoices[i] = 0;
        }
    }
}

void UIAUDIO::StopSound(int voice)
{
    if (_globals.mEnableSound && mVoices[voice] && mSampleIds[voice]) {
        _pAudiosampleman->DelRefAsync(mSampleIds[voice], 1);
        mSampleIds[voice] = 0;
        mSamples[voice] = 0;
        if (mPlaying[voice]) {
            _pActualAudio->UnbindVoice(mVoices[voice]);
            mPlaying[voice] = 0;
        }
    }
}

// BUG: after removing the old entry of the same name, the loop steps on through the free list.
int UIAUDIO::InstallEntry(const char *name, u32 sound, const char *bank)
{
    if (mFree) {
        int removed = 0;
        for (Record *record = mHead; record != 0 && !removed; record = record->mNext) {
            if (strcmp(record->mName, name) == 0) {
                RemoveEntry(record);
                removed = 1;
            }
        }
        AddEntry(name, sound, bank);
        return 1;
    }
    return 0;
}

int UIAUDIO::UnInstallEntry(const char *name)
{
    for (Record *record = mHead; record != 0; record = record->mNext) {
        if (record->mName == name || strcmp(record->mName, name) == 0) {
            RemoveEntry(record);
            return 1;
        }
    }
    return 0;
}

int UIAUDIO::UnInstallAllEntries(const char *bank)
{
    int found = 0;
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (record->mBank == bank) {
            RemoveEntry(record);
            found = 1;
        }
        record = next;
    }
    return found;
}

void UIAUDIO::Update()
{
    for (int i = 0; i < 5; i++)
        UpdateAudioLoad(i);
}
