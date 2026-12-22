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

// The item takes its tiles off the map before it works them out again.
void PassiveInfluenceMap::AddItemToMap(PassiveInfluenceItem *item)
{
    if (item->GetTileVector()->size() != 0)
        RemoveItemFromMap(item);
    CalculateAffectedArea(item);
    PassiveInfluenceTileVector *tiles = item->GetTileVector();
    for (u32 i = 0; i < tiles->size(); i++)
        At((*tiles)[i].field_0x0, (*tiles)[i].field_0x4).push_back(item);
}

void PassiveInfluenceMap::RemoveItemFromMap(PassiveInfluenceItem *item)
{
    PassiveInfluenceTileVector *tiles = item->GetTileVector();
    for (u32 i = 0; i < tiles->size(); i++) {
        ItemVector &items = At((*tiles)[i].field_0x0, (*tiles)[i].field_0x4);
        for (PassiveInfluenceItem **it = items.begin(); it != items.end(); it++) {
            if (*it == item) {
                do {
                    items.erase(it);
                } while (0);
                break;
            }
        }
    }
    PassiveInfluenceTileVector empty = PassiveInfluenceTileVector(eastl::allocator());
    empty.swap(*tiles);
}

void PassiveInfluenceMap::EmptyMap()
{
    for (int x = 0; x < mXSize; x++) {
        for (int y = 0; y < mYSize; y++) {
            ItemVector &items = At(x, y);
            do {
                ItemVector empty = ItemVector(eastl::allocator());
                empty.swap(items);
            } while (0);
        }
    }
}
