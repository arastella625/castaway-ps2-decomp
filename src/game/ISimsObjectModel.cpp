#include "game/ISimsObjectModel.h"
#include "game/EIWallPart.h"
#include "game/simulator/core/cXObject.h"

// The room on the far side of a door or window's wall, or -1 for an object that isn't one.
s16 ISimsObjectModel::GetAdjacentRoom(bool refresh)
{
    if (refresh)
        mWall = 0;
    if (mObject->IsPortal()) {
        if (!mWall)
            SetWallForPortal();
        if (mWall)
            return mWall->GetAdjacentRoom();
    }
    return -1;
}

void ISimsObjectModel::UpdateAnimController()
{
    mAnimController.Update(0, 0, EVec3(1.0f));
}
