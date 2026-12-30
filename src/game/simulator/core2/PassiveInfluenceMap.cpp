#include "game/simulator/core2/PassiveInfluenceMap.h"

#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/PassiveInfluenceItem.h"
#include "game/simulator/core2/PassiveInfluenceObject.h"
#include "game/simulator/core2/PassiveInfluenceTarget.h"

// This list's nodes are allocated with no alignment given, where the other lists pass 4.
typedef eastl::pair<cXObject *, int> AppliedTo;
template <> inline eastl::ListNode<AppliedTo> *eastl::list<AppliedTo, eastl::allocator>::DoAllocateNode()
{
    return (eastl::ListNode<AppliedTo> *)mAllocator.allocate(sizeof(eastl::ListNode<AppliedTo>), 0, 0);
}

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

int PassiveInfluenceMap::ApplyInfluence(PassiveInfluenceObject *object, PassiveInfluenceTarget *target)
{
    s16 id = object->GetObject()->GetID();
    cXObject *targetObject = target->GetObject();
    if (targetObject->RunTree((ObjEntryPoint)0xd, id, 0) == 1) {
        if (!targetObject->IsInWorldOutOfLine())
            return 1;
        int ticks = targetObject->GetTemp(0);
        if (ticks == 0)
            ticks = 30;
        do {
            target->mApplied.push_back(eastl::pair<cXObject *, int>(object->GetObject(), ticks));
        } while (0);
        return 1;
    }
    return 0;
}

// Wii's name. The first object that reaches the target's tiles, has its kind and hasn't been applied
// to it yet is applied. The result is that tree's, or 1 when there is no such object.
int PassiveInfluenceMap::CheckObjectInfluence(PassiveInfluenceTarget *target)
{
    PassiveInfluenceTileVector *tiles = target->GetTileVector();
    for (u32 i = 0; i < tiles->size(); i++) {
        ItemVector &items = At((*tiles)[i].field_0x0, (*tiles)[i].field_0x4);
        for (u32 j = 0; j < items.size(); j++) {
            if (items[j]->GetType() == 1) {
                PassiveInfluenceObject *object = (PassiveInfluenceObject *)items[j];
                if (object->field_0x1b == target->field_0x18) {
                    eastl::list<eastl::pair<cXObject *, int>, eastl::allocator>::iterator it;
                    for (it = target->mApplied.begin(); it != target->mApplied.end(); it++) {
                        if ((*it).first == object->GetObject())
                            break;
                    }
                    if (!(it != target->mApplied.end()))
                        return ApplyInfluence(object, target);
                }
            }
        }
    }
    return 1;
}
