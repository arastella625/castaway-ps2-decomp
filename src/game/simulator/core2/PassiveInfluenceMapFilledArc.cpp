// The game calls CTilePt's members here.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core2/PassiveInfluenceMap.h"

#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/PassiveInfluenceItem.h"

// Wii's name. One row of the filled arc: the tiles from x0 to x1 that are in the item's room.
void PassiveInfluenceMap::FilledArc_Line(int x0, int x1, int y, PassiveInfluenceItem *item)
{
    cFixedWorld *world = GetFixedWorld();
    cXObject *object = item->GetObject();
    CTilePt tile;
    if (y < 0 || y >= mYSize)
        return;
    if (x1 < 0 || x0 >= mXSize)
        return;
    if (x0 < 0)
        x0 = 0;
    if (x1 >= mXSize)
        x1 = mXSize - 1;
    if (x0 > x1)
        return;
    for (int x = x0; x <= x1; x++) {
        tile.Set(x, y);
        if (object->GetRoom() == world->GetRoom(tile)) {
            PassiveInfluenceTileVector *tiles = item->GetTileVector();
            TilePt covered;
            covered.field_0x0 = x;
            covered.field_0x4 = y;
            tiles->push_back(covered);
        }
    }
}
