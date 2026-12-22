#include "game/simulator/core2/PassiveInfluenceMap.h"

#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/PassiveInfluenceItem.h"

// A target covers the one tile it stands on.
void PassiveInfluenceMap::CalculateTargetArea(PassiveInfluenceItem *item)
{
    if (item->GetType() == 2) {
        cXObject *object = item->GetObject();
        int x = object->mTileX / 16;
        int y = object->mTileY / 16;
        PassiveInfluenceTileVector *tiles = item->GetTileVector();
        TilePt tile;
        tile.field_0x0 = x;
        tile.field_0x4 = y;
        tiles->push_back(tile);
    }
}
