#ifndef GAME_UI_CORE_UIAUDIO_H
#define GAME_UI_CORE_UIAUDIO_H

#pragma interface

#include "common/types.h"
#include "game/ui/core/UITables.h"

class EVoice;

class UIAUDIORecord {
public:
    UIAUDIORecord *mPrev; // 0x00
    UIAUDIORecord *mNext; // 0x04
    const char *mName;    // 0x08
    u32 mSound;           // 0x0c
    const char *mBank;    // 0x10
    // vptr                  0x14

    UIAUDIORecord() : mPrev(0), mNext(0), mName(0), mSound(0), mBank(0) {}
    virtual ~UIAUDIORecord();
};

// Wii: UIAUDIO, the singleton that plays the UI's sounds by name hash. 0x8C bytes on PS2
// (UIObjectBase::play_error_sound allocates it). Only what callers use is declared.
class UIAUDIO : public UIRecordList<UIAUDIORecord> {
public:
    typedef UIAUDIORecord Record;
    int mCurrent;           // 0x0c  the voice the next sound takes
    EVoice *mVoices[5];     // 0x10
    void *mSamples[5];      // 0x24  the loaded sample each voice plays
    u32 mSampleIds[5];      // 0x38
    f32 mVolumes[5];        // 0x4c
    f32 field_0x60[5];      // 0x60
    int mPlaying[5];        // 0x74
    // vptr                    0x88

    UIAUDIO();                  // 0x273678
    virtual ~UIAUDIO();         // 0x27ACE0
    void PlaySound(u32 sound);  // 0x2737C8
    void UpdateAudioLoad(int voice); // 0x2738C0, Wii's name
    void Update();              // 0x27B118
    void StopSound(int voice);  // 0x27B168
    // Wii keeps it as a function; PS2 inlines it.
    u32 GetSound(const char *name)
    {
        for (Record *record = mHead; record != 0; record = record->mNext) {
            if (strcmp(record->mName, name) == 0) {
                MoveToFront(record);
                return record->mSound;
            }
        }
        return 0;
    }
    // Return types from the Wii's UIObjectBase::InstallAudio, which returns their result.
    int InstallEntry(const char *name, u32 sound, const char *bank); // 0x27ADE8
    int UnInstallEntry(const char *name);                            // 0x27AF60
    int UnInstallAllEntries(const char *bank);                       // 0x27B058

    void AddEntry(const char *name, u32 sound, const char *bank)
    {
        Record *record = TakeFree();
        Append(record);
        record->mName = name;
        record->mSound = sound;
        record->mBank = bank;
    }
    void RemoveEntry(Record *record)
    {
        Unlink(record);
        mFree->mName = 0;
        mFree->mSound = 0;
        mFree->mBank = 0;
    }

    static UIAUDIO *s_pInstance; // 0x49292C

    // Wii keeps Instance as a function; PS2 inlines it with no null test after the new.
    static UIAUDIO *Instance()
    {
        if (s_pInstance == 0)
            s_pInstance = new UIAUDIO;
        return s_pInstance;
    }
};

#endif
