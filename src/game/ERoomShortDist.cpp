#include "game/ERoom.h"
#include "game/ERoomWall.h"

// For every room, how near its nearest wall is to the camera of one view, and from that how far the
// room is faded.
void ERoom::CalShortDistToCam(int context)
{
    ERedBlackTreeNode *walls = mRoomWalls.Head();
    ERedBlackTreeNode *occlude = mOcclude.Head();
    while (walls) {
        WallList *list = TRoomTree<WallList *>::GetValue(walls);
        ERoomOcclude *room = TRoomTree<ERoomOcclude *>::GetValue(occlude);
        room->mShortDist[context] = 10000.0f;
        NLIteratorPtrType *node = list->Head();
        while (node) {
            f32 distance = WallList::GetValue(node)->CalShortDistToCam(context);
            if (distance < room->mShortDist[context])
                room->mShortDist[context] = distance;
            node = node->mNext;
        }
        room->mDistFade[context] = (mFadeFar - room->mShortDist[context]) / (mFadeFar - mFadeNear);
        if (room->mDistFade[context] < 0.0f)
            room->mDistFade[context] = 0.0f;
        else if (room->mDistFade[context] > 1.0f)
            room->mDistFade[context] = 1.0f;
        walls = walls->mNext;
        occlude = occlude->mNext;
    }
}
