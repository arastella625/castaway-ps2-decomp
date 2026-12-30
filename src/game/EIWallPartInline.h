#ifndef GAME_EIWALLPARTINLINE_H
#define GAME_EIWALLPARTINLINE_H

#include "engine/manager/EModelManager.h"
#include "game/EIWallPart.h"

// Only a wall at the top location gets a shadow model: its own model when outside is on both
// sides, a remapped one when a room is on one side only.
inline void EIWallPart::GetShadowModelInline()
{
    u32 id = 0;
    s16 location, sub;
    GetLocationId(location, sub);
    if (location == 0) {
        if (mRooms[0] == 0 && mRooms[1] == 0)
            id = mData.mModelID;
        else if (mRooms[0] == 0 || mRooms[1] == 0)
            id = RemapWallShadowId(mData.mModelID);
    }
    if (id)
        mShadowModel = _modelman.AddRef(id, 0, 0);
}

#endif
