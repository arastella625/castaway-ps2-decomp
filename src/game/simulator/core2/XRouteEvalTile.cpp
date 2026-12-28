// The game calls CTilePt's members here.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core2/cXPerson.h"

#include "game/simulator/core/FixedWorld.h"

// How good a tile is as the end of a route: 0 no use, 1 something is in the way, 2 another room,
// 3 a wall is in the way, 4 a Sim is in the way, 5 free.
int XRoute::EvalTileForGoal(FTilePt &tile, int direction)
{
    if (GetFixedWorld()->OutOfBounds(CTilePt(tile, 0)))
        return 0;
    if (!GetRoutingSlot()->GetIgnoreRooms()) {
        CTilePt here(tile, mStart->GetLevelOutOfLine());
        if (GetFixedWorld()->GetRoomInline(here) != mStart->GetRoom())
            return 2;
        if (direction != -1) {
            int walls = cXObject::GetWallBlockFlagsAtTile(here, (direction + 4) & 7);
            if (walls & 1)
                return 3;
            if ((direction & 1) && ((walls & 2) || (walls & 0x80)))
                return 3;
        }
    }
    gPlacementConflict = 0;
    if (!mStart->CanPlace(tile, mStart->GetLevelOutOfLine(), 0, 0)) {
        switch (gPlacementError) {
        case 7:
            return 3;
        case 11:
            if (gPlacementConflict && gPlacementConflict != field_0x80) {
                mBlockingObjectID = gPlacementConflict->mID;
                if (gPlacementConflict->GetType() == 2)
                    return 4;
                return 1;
            }
            break;
        case 1:
            return 0;
        default:
            return 0;
        }
    }
    return 5;
}
