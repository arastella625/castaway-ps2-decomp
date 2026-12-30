// The game calls the tile's constructor and destructor here.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core/AmbientScorePlayer.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core/cGZSnd.h"
#include "game/simulator/utility/Random.h"

extern cIGZSndSys *g_pSndSys; // 0x5108F4
extern "C" f32 cosf(f32 x);
extern "C" f32 sinf(f32 x);

// Picks one of the sound's samples, gives it a speed and a direction within its range, places it,
// works out its room if only that room may hear it, and plays it.
bool AmbientSoundPlayer::Start()
{
    if (mSound->mSounds.size() == 0)
        return false;
    mSoundID = mSound->mSounds[SRand(mSound->mSounds.size())];
    if (g_pSndSys)
        mPlaying = g_pSndSys->CreateSoundEffect(mSoundID, _sysclock.GetSec(), false);
    else
        mPlaying = 0;
    if (mSound->mSpeed) {
        // The direction is a byte for the whole circle, the range is in degrees.
        f32 angle = (mSound->mDirection * 360 / 255 - mSound->mDirectionRange +
                        (int)SRand((int)(mSound->mDirectionRange * 20.0f) + 1) * 0.1f) *
            (3.14159265f * (1.0f / 180.0f));
        mVelocityY = sinf(angle);
        mVelocityX = cosf(angle);
        mVelocityX = mVelocityX * 0.1f * mSound->mSpeed;
        mVelocityY = mVelocityY * 0.1f * mSound->mSpeed;
    } else {
        mVelocityX = 0.0f;
        mVelocityY = 0.0f;
    }
    SetInitialSoundPosition();
    if (mSound->mFlags & 2) {
        mRoom = 0;
        switch (mSound->mPlacement) {
        case 0:
        case 1:
        case 2:
        case 5:
            if (GetFixedWorld() && mPosition.x >= 0.0f && mPosition.x < GetFixedWorld()->GetYSize() &&
                mPosition.y >= 0.0f && mPosition.y < GetFixedWorld()->GetXSize()) {
                CTilePt tile(mPosition.y, mPosition.x, 1);
                mRoom = GetFixedWorld()->GetRoomIdFromPoint(tile);
            }
            break;
        }
    } else {
        mRoom = -1;
    }
    if (mPlaying) {
        UpdatePanAndVolume();
        mPlaying->SetPan(field_0x10);
        UpdateSoundVolume();
        mPlaying->SetTimeToPlayAt(_sysclock.GetSec());
        mPlaying->Play();
    }
    return true;
}
