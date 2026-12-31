#ifndef GAME_UI_CORE_OPTIONSRECON_H
#define GAME_UI_CORE_OPTIONSRECON_H

#include "common/types.h"

struct MemoryDevicePort_t;

// Wii: OptionsRecon, the saved game options, at EGlobal::mOptionsRecon (PS2 +0x1F8, Wii
// +0x1FC). Only the fields O2TTarget's Remember and Restore functions copy are declared: they
// pair each field with a named O2TTarget static, which names it. The Wii keeps the flags as
// bytes; PS2 has words for them and bytes for the volumes. GenericSimCall 0x32 declares its own
// copy with only GetIsMusicGenreEnabled, in cXObjectPrims.cpp.
class OptionsRecon {
public:
    bool mFreeWill;              // 0x00  Wii 0x0
    bool mFreeWillClassic;       // 0x04  Wii 0x1
    bool mRumbleOn;              // 0x08  Wii 0x2
    bool field_0xc;              // 0x0c
    bool field_0x10;             // 0x10
    bool field_0x14;             // 0x14
    bool field_0x18;             // 0x18
    bool mCameraRotate;          // 0x1c  Wii 0x7
    u8 mSFXVolume;               // 0x20  Wii 0x8
    u8 mMusicVolume;             // 0x21  Wii 0x9
    // Wii: the volume read as a signed byte (cGZMusic::Play).
    s8 GetMusicVolume() const { return *(const s8 *)&mMusicVolume; }
    s8 GetSFXVolume() const { return *(const s8 *)&mSFXVolume; }
    s8 GetVoiceVolume() const { return *(const s8 *)&mVoiceVolume; }
    s8 GetAmbientVolume() const { return *(const s8 *)&mAmbientVolume; }
    u8 field_0x22;               // 0x22  another volume by its range and default
    s8 mScreenXOffset;           // 0x23  Wii 0xB: UseOptionsScreenAdjustXY keeps it to -25..25
    s8 mScreenYOffset;           // 0x24  Wii 0xC
    u8 pad_0x25[0x3];
    bool mCameraRotateDC;        // 0x28  Wii 0xD
    u8 mVoiceVolume;             // 0x2c  Wii 0xE
    u8 mAmbientVolume;           // 0x2d  Wii 0xF
    u8 mDelayInitiateFreeWill;   // 0x2e  Wii 0x10
    u8 pad_0x2f[0x29];
    s8 field_0x58;               // 0x58
    u8 field_0x59;               // 0x59  1 to 10
    bool field_0x5c;             // 0x5c
    u32 mMusicSelections[6];     // 0x60  Wii 0x2C: MSSTarget::CommitMusicSelections. Name ours.
    // LoadGameTarget::PerformLoad keeps one on the stack in a 0x90-byte slot, so the class is
    // over 0x80 bytes; 0x90 is the most it can be. Nothing read past 0x78 yet.
    u32 pad_0x78[6];

    OptionsRecon();                              // 0x34D818
    // Reads the options from the save on the port; 1 is success.
    int ReadIn(const MemoryDevicePort_t &port);  // 0x3399E0
    void ResetToDefaults();                              // 0x34D840
    void DoStream(class ReconBuffer *buffer, int version); // 0x3395B0
    int WriteOut();                                       // 0x339898
    int GetMusicGenreSongCount(int genre) const; // 0x34D9C8, Wii's name
    // Wii's names (game/unity); a genre is 0 to 5, a song a bit of mMusicSelections[genre].
    int GetMusicGenreIndex(u32 id) const;                         // 0x34D958
    bool SetIsSongEnabled(int genre, int song, bool enabled);     // 0x34DAD0
    bool GetIsSongEnabledByIndex(int genre, int song) const;      // 0x34DB40
    bool GetIsSongEnabledByIndexInline(int genre, int song) const;
    bool GetIsSongEnabledByResourceID(int genre, u32 id) const;   // 0x34DB80
    bool GetIsMusicGenreEnabled(int genre) const;                 // 0x34DA18
};

#endif
