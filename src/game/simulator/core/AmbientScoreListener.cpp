// The game calls the tile's constructor and destructor here.
#define CTILEPT_DECLARE_ONLY
#define AMBIENTSCORE_INLINE inline
#include "game/simulator/core/AmbientScorePlayer.h"
#include "game/simulator/core/FixedWorld.h"

// Places an ear, and works out which room it is in: 0 off the grid, -1 with no lot loaded.
void AmbientScorePlayer::UpdateListener(u32 index, const EVec3 &position, const EVec3 &direction)
{
    if (index >= mListeners.size())
        SetListenerCount(index + 1);
    ListenerInfo &listener = mListeners[index];
    listener.mPosition = position;
    listener.mDirection = direction;
    if (GetFixedWorld()) {
        if (listener.mPosition.x < 0.0f || listener.mPosition.x >= GetFixedWorld()->GetYSize() ||
            listener.mPosition.y < 0.0f || listener.mPosition.y >= GetFixedWorld()->GetXSize()) {
            listener.mRoom = 0;
        } else {
            CTilePt tile(listener.mPosition.y, listener.mPosition.x, 1);
            listener.mRoom = GetFixedWorld()->GetRoomIdFromPoint(tile);
        }
    } else {
        listener.mRoom = -1;
    }
}
