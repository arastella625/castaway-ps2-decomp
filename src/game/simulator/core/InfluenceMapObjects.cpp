#include "game/simulator/core/InfluenceMap.h"
#include "common/EVec2.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/ITreeTableEntry.h"

// The object's rectangle, grown by the entry's activation extents (in quarter tiles) or by two
// tiles past the object's own size, turned with the object and cut to the lot.
void InfluenceMap::CalculateAffectedArea(cXObject *object, const ITreeTableEntry *entry, FTileRect &rect) const
{
    u8 subtileX;
    u8 subtileY;
    u8 minX;
    u8 maxX;
    u8 maxY;
    u8 minY;
    if (entry->GetUseCustomActivation()) {
        entry->GetActivationSubtile(subtileX, subtileY);
        entry->GetActivationExtents(minX, maxX, maxY, minY);
    } else {
        int width;
        int height;
        object->GetNumTiles(width, height);
        subtileX = 0;
        subtileY = 0;
        minY = 8;
        minX = 8;
        maxX = width * 4 + 4;
        maxY = height * 4 + 4;
    }
    rect.SetWhole(-8 - minY * 4, -8 - minX * 4, maxX * 4 + 8, maxY * 4 + 8);
    FTilePt offset;
    offset.Set(subtileX - (object->mDef[0xb] >> 8), subtileY - (object->mDef[0xb] & 0xff));
    rect += offset;
    if (!object->IsPerson())
        rect.Rotate(object->GetData(1));
    rect += object->GetLocationRef();
    if (rect.mMinX < 0)
        rect.mMinX = 0;
    if (rect.mMinY < 0)
        rect.mMinY = 0;
    if (rect.mMaxX > mXSize * 16)
        rect.mMaxX = mXSize * 16;
    if (rect.mMaxY > mYSize * 16)
        rect.mMaxY = mYSize * 16;
}

// Of the entries without their own activation area, only the first counts: they share one.
void InfluenceMap::AddObjectToMap(cXObject *object)
{
    cXObject *leader = object->GetInteractionLeader();
    if (object == leader && leader->IsInWorldOutOfLine() && leader->GetISimInstance()) {
        TreeTab *table = leader->mSelector->GetTreeTab();
        if (table) {
            bool hasDefault = false;
            int count = table->CountEntries();
            for (int i = 0; i < count; i++) {
                bool add = false;
                const ITreeTableEntry *entry = (const ITreeTableEntry *)table->GetNthEntry(i);
                if (entry->GetUseCustomActivation()) {
                    add = true;
                } else if (!hasDefault) {
                    hasDefault = true;
                    add = true;
                }
                if (add)
                    AddObjectEntry(leader, entry);
            }
        }
    }
}

// Tiles behind a wall are left out, except for the objects of one semi-global file.
void InfluenceMap::AddObjectEntry(cXObject *object, const ITreeTableEntry *entry)
{
    FTileRect rect;
    CalculateAffectedArea(object, entry, rect);
    EVec2 from = object->GetLocationRef().ToWorldSpace2();
    EVec2 to;
    EVec2 hit;
    for (int x = rect.mMinX / 16; x <= (rect.mMaxX - 1) / 16; x++) {
        for (int y = rect.mMinY / 16; y <= (rect.mMaxY - 1) / 16; y++) {
            to.y = x + 0.5f;
            to.x = y + 0.5f;
            if (object->mSelector->mSemiNamespaceID == 0x19a5f7
                || !CollisionMap::DoesCollideEnvironment(from, to, 0.1f, false, false, false, hit, 0))
                mLists[x * mYSize + y].AddObject(object);
        }
    }
}

void InfluenceMap::RemoveObjectFromMap(cXObject *object)
{
    cXObject *leader = object->GetInteractionLeader();
    if (object == leader && leader->IsInWorldOutOfLine() && leader->GetISimInstance()) {
        TreeTab *table = leader->mSelector->GetTreeTab();
        if (table) {
            bool hasDefault = false;
            int count = table->CountEntries();
            for (int i = 0; i < count; i++) {
                bool remove = false;
                const ITreeTableEntry *entry = (const ITreeTableEntry *)table->GetNthEntry(i);
                if (entry->GetUseCustomActivation()) {
                    remove = true;
                } else if (!hasDefault) {
                    hasDefault = true;
                    remove = true;
                }
                if (remove)
                    RemoveObjectEntry(leader, entry);
            }
        }
    }
}

void InfluenceMap::RemoveObjectEntry(cXObject *object, const ITreeTableEntry *entry)
{
    FTileRect rect;
    CalculateAffectedArea(object, entry, rect);
    for (int x = rect.mMinX / 16; x <= (rect.mMaxX - 1) / 16; x++) {
        for (int y = rect.mMinY / 16; y <= (rect.mMaxY - 1) / 16; y++)
            mLists[x * mYSize + y].RemoveObject(object);
    }
}
