#include "game/simulator/core/AmbientScorePlayer.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core/cGZSnd.h"
#include "game/simulator/core2/HitMan.h"

// The volume and pan the listeners hear it at. A looping sound with hours fades over the quarter of
// an hour at each end; ducking halves or silences it; and one kept to its room is quieter (45%)
// when no listener is in there.
void AmbientSoundPlayer::UpdatePanAndVolume()
{
    int a = 0;
    int b = 0;
    int c = 0;
    int d = 0;
    int volume, pan;
    if (Globs::pEORGlobals &&
        cBoxX::GetSurroundVol(mScorePlayer, mPosition, 0.0f, mSound->mDistance, a, b, c, d)) {
        cBoxX::ConvertSurroundToVolPan(a, b, c, d, volume, pan);
    } else {
        volume = 0;
        pan = 0x200;
        field_0x10 = 0x200;
    }
    if (pan != field_0x10 && mPlaying) {
        field_0x10 = pan;
        mPlaying->SetPan(pan);
    }
    if ((mSound->mFlags & 1) && !(mSound->mFlags & 8) && mSound->mStartHour != mSound->mEndHour) {
        f32 time = mScorePlayer->GetTime();
        f32 since = time - mSound->mStartHour;
        if (since < 0.25f && since >= 0.0f) {
            volume = (int)(volume * since * 4.0f);
        } else {
            f32 left = mSound->mEndHour - time;
            if (left < 0.25f && left >= 0.0f)
                volume = (int)(volume * left * 4.0f);
        }
    }
    if (AmbientScorePlayer::s_duckAmbient) {
        if (cTrack::s_superDuckEnabled)
            volume = 0;
        else
            volume = volume / 2;
    }
    if (mSound->mFlags & 2) {
        bool heard = false;
        for (const AmbientScorePlayer::ListenerInfo *listener = mScorePlayer->GetListenerInfos().begin();
             listener != mScorePlayer->GetListenerInfos().end(); ++listener) {
            if (listener->mRoom == mRoom) {
                heard = true;
                break;
            }
        }
        if (!heard)
            volume = (u32)(volume * 0.45f);
    }
    if (volume != mVolume) {
        mVolume = volume;
        UpdateSoundVolume();
    }
}
