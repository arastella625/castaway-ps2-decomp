#include "game/simulator/core/AmbientScorePlayer.h"

// Moves the playing sounds along. Then, once a second, drops the finished ones and may start one of
// the sounds that suit the hour, the listeners and the weather.
void AmbientScorePlayer::Update()
{
    if (!mScore || !mPlayers)
        return;
    for (int i = 0; i < mPlayerCount; ++i) {
        if (mPlayers[i].IsValid())
            mPlayers[i].Update();
    }
    int elapsed = timeGetTime() - mLastUpdate;
    if (elapsed > 0 && elapsed < 1000)
        return;
    mLastUpdate = timeGetTime();
    RemoveFinishedSounds();
    switch (mState) {
    case kPlaying: {
        int total = 0;
        eastl::vector<const ERAmbientSound *, eastl::allocator> sounds = eastl::allocator();
        for (const ERAmbientSound *sound = mScore->mSounds.begin(); sound != mScore->mSounds.end(); ++sound) {
            if (sound->mSounds.size() && SoundRangeCoversCurTime(sound) && !SoundAlreadyPlaying(sound) &&
                SoundInHearingDistance(sound) && SoundAllowedByWeatherState(sound)) {
                total += sound->mProbability;
                sounds.push_back(sound);
            }
        }
        if (total == 0 || sounds.size() == 0)
            return;
        int missing = field_0x18 - mActiveCount;
        if (missing < 0)
            missing = 0;
        if (mActiveCount < mPlayerCount) {
            AmbientSoundPlayer *player = AddSoundBasedOnProbability(sounds, total, missing > 0);
            if (player)
                player->Start();
        }
        break;
    }
    }
}
