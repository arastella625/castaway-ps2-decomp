#include "game/ui/core/OptionsRecon.h"
#include "common/ReconBuffer.h"

extern "C" void *memset(void *to, int value, unsigned int size);

void OptionsRecon::ResetToDefaults()
{
    mFreeWill = true;
    mFreeWillClassic = true;
    mRumbleOn = true;
    field_0xc = true;
    field_0x10 = false;
    field_0x14 = false;
    mSFXVolume = 9;
    mMusicVolume = 6;
    mVoiceVolume = 10;
    mAmbientVolume = 8;
    field_0x22 = 10;
    mScreenXOffset = 0;
    mScreenYOffset = 0;
    field_0x58 = -1;
    field_0x59 = 10;
    field_0x5c = false;
    mDelayInitiateFreeWill = 10;
    field_0x18 = true;
    mCameraRotate = false;
    mCameraRotateDC = false;
    memset(mMusicSelections, 0, sizeof(mMusicSelections));
    for (int genre = 0; genre < 6; genre++) {
        int count = GetMusicGenreSongCount(genre);
        for (int song = 0; song < count; song++)
            SetIsSongEnabled(genre, song, true);
    }
}

// Streams one volume, keeping what a save holds between `low` and 10.
static inline void StreamVolume(ReconBuffer *buffer, s8 &volume, int low)
{
    buffer->Recon8(&volume, 1);
    if (buffer->IsReading()) {
        if (volume < low)
            volume = low;
        if (volume > 10)
            volume = 10;
    }
}

void OptionsRecon::DoStream(ReconBuffer *buffer, int version)
{
    buffer->ReconBool(&mFreeWill);
    buffer->ReconBool(&mRumbleOn);
    buffer->ReconBool(&field_0xc);
    buffer->ReconBool(&field_0x10);
    buffer->ReconBool(&field_0x14);
    StreamVolume(buffer, (s8 &)mSFXVolume, 0);
    StreamVolume(buffer, (s8 &)mMusicVolume, 0);
    StreamVolume(buffer, (s8 &)field_0x22, 0);
    buffer->Recon8(&mScreenXOffset, 1);
    buffer->Recon8(&mScreenYOffset, 1);
    buffer->Recon8(&field_0x58, 1);
    buffer->ReconBool(&field_0x18);
    buffer->ReconBool(&mCameraRotate);
    StreamVolume(buffer, (s8 &)mVoiceVolume, 0);
    StreamVolume(buffer, (s8 &)mAmbientVolume, 0);
    buffer->ReconBool(&mCameraRotateDC);
    if (version >= 10)
        buffer->Recon32((int *)mMusicSelections, 6);
    if (version >= 11) {
        StreamVolume(buffer, (s8 &)field_0x59, 1);
        buffer->ReconBool(&field_0x5c);
    } else {
        field_0x5c = false;
        field_0x59 = 10;
    }
    if (version >= 12)
        StreamVolume(buffer, (s8 &)mDelayInitiateFreeWill, 1);
    else
        mDelayInitiateFreeWill = 10;
    if (version >= 13)
        buffer->ReconBool(&mFreeWillClassic);
}
