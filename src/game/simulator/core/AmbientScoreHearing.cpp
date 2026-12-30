#include "game/simulator/core/AmbientScorePlayer.h"

// Whether any listener is near enough: within the distance of a point, or in the box widened by it.
// With flag 4 it is the other way round: outside the box, or within the distance of its walls.
int AmbientScorePlayer::SoundInHearingDistance(const ERAmbientSound *sound)
{
    for (ListenerInfo *listener = mListeners.begin(); listener != mListeners.end(); ++listener) {
        switch (sound->mPlacement) {
        case 0: {
            EVec3 offset(listener->mPosition.x - sound->mPosition.x, listener->mPosition.y - sound->mPosition.y,
                listener->mPosition.z - sound->mPosition.z);
            int distance = sound->mDistance;
            if (offset.MagSq() < distance * distance)
                return 1;
            break;
        }
        case 1:
        case 3:
        case 5:
            return 1;
        case 2:
        case 4:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
            if (sound->mFlags & 4) {
                if (listener->mPosition.x < sound->mPosition.x + sound->mDistance ||
                    listener->mPosition.x > sound->mOtherCorner.x - sound->mDistance ||
                    listener->mPosition.y < sound->mOtherCorner.y + sound->mDistance ||
                    listener->mPosition.y > sound->mPosition.y - sound->mDistance ||
                    listener->mPosition.z < sound->mOtherCorner.z + sound->mDistance ||
                    listener->mPosition.z > sound->mPosition.z - sound->mDistance)
                    return 1;
            } else {
                if (listener->mPosition.x > sound->mPosition.x - sound->mDistance &&
                    listener->mPosition.x < sound->mOtherCorner.x + sound->mDistance &&
                    listener->mPosition.y > sound->mOtherCorner.y - sound->mDistance &&
                    listener->mPosition.y < sound->mPosition.y + sound->mDistance &&
                    listener->mPosition.z > sound->mOtherCorner.z - sound->mDistance &&
                    listener->mPosition.z < sound->mPosition.z + sound->mDistance)
                    return 1;
            }
            break;
        }
    }
    return 0;
}
