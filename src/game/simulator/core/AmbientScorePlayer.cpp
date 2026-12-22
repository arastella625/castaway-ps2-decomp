#define AMBIENTSCORE_INLINE
#include "game/simulator/core/AmbientScorePlayer.h"

#include "common/EGlobal.h"
#include "game/simulator/core/cGZSnd.h"
#include "game/simulator/utility/Random.h"

// 0x244E60. Wii: Stop.
bool AmbientScorePlayer::Stop()
{
    mState = kStopped;
    return KillAllAmbientSounds();
}

// 0x244F48. Wii: SoundRangeCoversCurTime. A range that ends before it starts runs past midnight.
bool AmbientScorePlayer::SoundRangeCoversCurTime(const ERAmbientSound *sound) const
{
    if (sound->mStartHour < sound->mEndHour && sound->mStartHour <= mTime && mTime < sound->mEndHour)
        return true;
    if (sound->mStartHour >= sound->mEndHour && (sound->mStartHour <= mTime || mTime < sound->mEndHour))
        return true;
    return false;
}

// 0x245000. Wii: SoundAlreadyPlaying.
bool AmbientScorePlayer::SoundAlreadyPlaying(const ERAmbientSound *sound)
{
    for (int i = 0; i < mPlayerCount; ++i) {
        if (mPlayers[i].IsValid() && mPlayers[i].GetAmbientSound() == sound)
            return true;
    }
    return false;
}

// 0x245090. Wii: AddSoundBasedOnProbability. Picks one of the sounds by its weight. With a total
// under 100 the rest of the hundred picks none, unless one must play.
AmbientSoundPlayer *AmbientScorePlayer::AddSoundBasedOnProbability(
    eastl::vector<const ERAmbientSound *, eastl::allocator> &sounds, int total, bool always)
{
    int pick;
    if (total >= 100 || always)
        pick = SRand(total);
    else
        pick = SRand(100);
    if (total < pick)
        return 0;
    for (const ERAmbientSound **i = sounds.begin(); i != sounds.end(); ++i) {
        const ERAmbientSound *sound = *i;
        if (sound->mProbability >= pick)
            return AddNewAmbientSoundPlayer(sound);
        pick -= sound->mProbability;
    }
    return 0;
}

// 0x245180. Wii: KillAllAmbientSounds.
int AmbientScorePlayer::KillAllAmbientSounds()
{
    if (!mPlayers)
        return true;
    bool ok = true;
    for (int i = 0; i < mPlayerCount; ++i) {
        if (mPlayers[i].IsValid()) {
            if (!mPlayers[i].Stop()) {
                ok = false;
            } else {
                mPlayers[i].SetAmbientSound(0);
                --mActiveCount;
            }
        }
    }
    return ok;
}

// 0x245240. Wii: AddNewAmbientSoundPlayer, the first free player, given the sound.
AmbientSoundPlayer *AmbientScorePlayer::AddNewAmbientSoundPlayer(const ERAmbientSound *sound)
{
    for (int i = 0; i < mPlayerCount; ++i) {
        if (!mPlayers[i].IsValid()) {
            mPlayers[i].SetAmbientSound(sound);
            ++mActiveCount;
            return &mPlayers[i];
        }
    }
    return 0;
}

// 0x245820. Wii: AmbientSoundPlayer's constructor.
AmbientSoundPlayer::AmbientSoundPlayer()
    : mScorePlayer(0), mSound(0), mPlaying(0), mVolume(0), field_0x10(0),
      mPosition(0.0f, 0.0f, 0.0f), mVelocityX(0), mVelocityY(0), mSoundID(0), mRoom(-1)
{
}

// 0x245860.
AmbientSoundPlayer::~AmbientSoundPlayer()
{
    if (mPlaying) {
        mPlaying->Release();
        mPlaying = 0;
    }
    mSound = 0;
    mScorePlayer = 0;
}

// 0x2458C8. Wii: SetScorePlayer.
void AmbientSoundPlayer::SetScorePlayer(AmbientScorePlayer *player)
{
    mScorePlayer = player;
}

// 0x2458D0. Wii: SetAmbientSound.
void AmbientSoundPlayer::SetAmbientSound(const ERAmbientSound *sound)
{
    mSound = sound;
}

// 0x2458D8. Wii: Update.
void AmbientSoundPlayer::Update()
{
    UpdateSoundPosition();
    UpdatePanAndVolume();
}

// 0x245908. Wii: Stop.
bool AmbientSoundPlayer::Stop()
{
    if (mPlaying) {
        mPlaying->Stop();
        mPlaying->Release();
        mPlaying = 0;
    }
    mRoom = -1;
    return true;
}

// 0x245970. Wii: Pause.
bool AmbientSoundPlayer::Pause()
{
    if (mPlaying)
        mPlaying->Pause();
    return true;
}

// 0x2459A8. Wii: UnPause.
bool AmbientSoundPlayer::UnPause()
{
    if (mPlaying)
        mPlaying->Unpause();
    return true;
}

// 0x2459E0. Wii: UpdateSoundPosition. The sound drifts; a looping one also keeps to its place.
void AmbientSoundPlayer::UpdateSoundPosition()
{
    mPosition.x += mVelocityX * _dt;
    mPosition.y += mVelocityY * _dt;
    if (mSound->mFlags & 1)
        UpdateLoopingSoundPosition();
}

// 0x245A40. Wii: UpdateSoundVolume: the player's, the sound's and the score's percentages of the
// ambient volume.
void AmbientSoundPlayer::UpdateSoundVolume()
{
    if (mPlaying) {
        int volume = mVolume * mSound->mVolume / 100;
        volume = volume * mScorePlayer->GetAmbientScore()->mVolume / 100;
        mPlaying->SetVolume(volume * mScorePlayer->GetVolume() / 0x400);
    }
}

// 0x245AD8. Wii: GetAmbientSound.
const ERAmbientSound *AmbientSoundPlayer::GetAmbientSound() const
{
    return mSound;
}

// 0x245AE0. Wii: IsFinished.
bool AmbientSoundPlayer::IsFinished()
{
    bool finished = false;
    if (!mPlaying || !mPlaying->IsPlaying())
        finished = true;
    return finished;
}

// 0x245B30. Wii: IsValid.
bool AmbientSoundPlayer::IsValid() const
{
    return mScorePlayer && mSound;
}

// 0x1E67C0. Wii: Load. The old score goes, and the new one says how many players it needs.
bool AmbientScorePlayer::Load(const char *name)
{
    if (!KillAllAmbientSounds())
        return false;
    if (mScore) {
        g_ambientscoreman.DelRef(mScore->field_0x8, (EResourceManager::DelRefMode)1);
        mScore = 0;
    }
    mScore = (ERAmbientScore *)g_ambientscoreman.AddRef(name, 0, 0);
    if (mPlayers) {
        delete[] mPlayers;
        mPlayers = 0;
    }
    if (mScore) {
        field_0x18 = mScore->field_0x28;
        mPlayerCount = mScore->field_0x29;
        mPlayers = new AmbientSoundPlayer[mPlayerCount];
        for (int i = 0; i < mPlayerCount; ++i)
            mPlayers[i].SetScorePlayer(this);
    }
    return true;
}
