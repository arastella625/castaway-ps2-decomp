#include "game/simulator/core/AmbientScorePlayer.h"

// Keeps a looping sound near the listeners. With flag 4 it plays from the wall of its box nearest
// one of them, and on top of a listener who is outside. Otherwise the placement decides: with the
// first listener, or at the point of the box nearest any of them.
void AmbientSoundPlayer::UpdateLoopingSoundPosition()
{
    if (mSound->mFlags & 4) {
        f32 nearest = -1.0f;
        for (const AmbientScorePlayer::ListenerInfo *listener = mScorePlayer->GetListenerInfos().begin();
             listener != mScorePlayer->GetListenerInfos().end(); ++listener) {
            if (listener->mPosition.x < mSound->mPosition.x || listener->mPosition.x > mSound->mMaxX ||
                listener->mPosition.y < mSound->mMinY || listener->mPosition.y > mSound->mPosition.y ||
                listener->mPosition.z < mSound->mMinZ || listener->mPosition.z > mSound->mPosition.z) {
                mPosition = listener->mPosition;
                return;
            }
            EVec3 centre((mSound->mMaxX + mSound->mPosition.x) * 0.5f,
                (mSound->mPosition.y - mSound->mMinY) * 0.5f,
                (mSound->mPosition.z - mSound->mMinZ) * 0.5f);
            if (listener->mPosition.x < centre.x) {
                f32 distance = listener->mPosition.x - mSound->mPosition.x;
                if (nearest < 0.0f || distance < nearest) {
                    mPosition = listener->mPosition;
                    nearest = distance;
                    mPosition.x = mSound->mPosition.x;
                }
            } else {
                f32 distance = mSound->mMaxX - listener->mPosition.x;
                if (nearest < 0.0f || distance < nearest) {
                    mPosition = listener->mPosition;
                    nearest = distance;
                    mPosition.x = mSound->mMaxX;
                }
            }
            if (listener->mPosition.y < centre.y) {
                f32 distance = listener->mPosition.y - mSound->mMinY;
                if (nearest < 0.0f || distance < nearest) {
                    mPosition = listener->mPosition;
                    nearest = distance;
                    mPosition.y = mSound->mMinY;
                }
            } else {
                f32 distance = mSound->mPosition.y - listener->mPosition.y;
                if (nearest < 0.0f || distance < nearest) {
                    mPosition = listener->mPosition;
                    nearest = distance;
                    mPosition.y = mSound->mPosition.y;
                }
            }
            if (listener->mPosition.z < centre.z && mSound->mMinZ > 0.0f) {
                f32 distance = listener->mPosition.z - mSound->mMinZ;
                if (nearest < 0.0f || distance < nearest) {
                    mPosition = listener->mPosition;
                    nearest = distance;
                    mPosition.z = mSound->mMinZ;
                }
            } else {
                f32 distance = mSound->mPosition.z - listener->mPosition.z;
                if (nearest < 0.0f || distance < nearest) {
                    mPosition = listener->mPosition;
                    nearest = distance;
                    mPosition.z = mSound->mPosition.z;
                }
            }
        }
    } else {
        switch (mSound->mPlacement) {
        case 1:
        case 3:
            if (mScorePlayer->GetListenerInfos().size()) {
                mPosition.x = mScorePlayer->GetListenerInfos().begin()->mPosition.x;
                // BUG: the y goes to x as well, so the sound keeps its old y.
                mPosition.x = mScorePlayer->GetListenerInfos().begin()->mPosition.y;
                mPosition.z = mScorePlayer->GetListenerInfos().begin()->mPosition.z;
            }
            break;
        case 2:
        case 4:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13: {
            EVec3 point;
            EVec3 offset;
            f32 nearest = -1.0f;
            for (const AmbientScorePlayer::ListenerInfo *listener = mScorePlayer->GetListenerInfos().begin();
                 listener != mScorePlayer->GetListenerInfos().end(); ++listener) {
                    if (listener->mPosition.x >= mSound->mPosition.x)
                    point.x = mSound->mMaxX <? listener->mPosition.x;
                else
                    point.x = mSound->mPosition.x;
                if (listener->mPosition.y >= mSound->mMinY)
                    point.y = mSound->mPosition.y <? listener->mPosition.y;
                else
                    point.y = mSound->mMinY;
                if (listener->mPosition.z >= mSound->mMinZ)
                    point.z = mSound->mPosition.z <? listener->mPosition.z;
                else
                    point.z = mSound->mMinZ;
                offset = listener->mPosition - point;
                f32 distance = offset.MagSq();
                if (nearest < 0.0f || distance < nearest) {
                    mPosition = point;
                    nearest = distance;
                }
            }
            break;
        }
        case 0:
        case 5:
            break;
        }
    }
}
