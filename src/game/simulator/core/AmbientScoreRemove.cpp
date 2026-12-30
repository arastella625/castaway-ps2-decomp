#include "game/simulator/core/AmbientScorePlayer.h"

// SoundRangeCoversCurTime (0x244F48), which the game has inline here.
static inline bool CoversTime(const AmbientScorePlayer *player, const ERAmbientSound *sound)
{
    if (sound->mStartHour < sound->mEndHour && sound->mStartHour <= player->mTime && player->mTime < sound->mEndHour)
        return true;
    if (sound->mStartHour >= sound->mEndHour && (sound->mStartHour <= player->mTime || player->mTime < sound->mEndHour))
        return true;
    return false;
}

// Stops the looping sounds whose hours are over and frees the players of the ones that have ended.
void AmbientScorePlayer::RemoveFinishedSounds()
{
    for (int i = 0; i < mPlayerCount; ++i) {
        if (mPlayers[i].IsValid()) {
            if (mPlayers[i].GetAmbientSound()->mFlags & 1) {
                if (!CoversTime(this, mPlayers[i].GetAmbientSound())) {
                    mPlayers[i].Stop();
                    mPlayers[i].SetAmbientSound(0);
                    --mActiveCount;
                }
            } else if (mPlayers[i].IsFinished()) {
                mPlayers[i].Stop();
                mPlayers[i].SetAmbientSound(0);
                --mActiveCount;
            }
        }
    }
}
