#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/ObjSelector.h"

u32 cXMTObject::ReconType()
{
    return 0x584d544f;
}

// Each part's offset from the first part, turned by the first part's direction (its data 1).
// Each part's own data 1 is read too, and not used.
void cXMTObject::AssignOffsets()
{
    cXMTObject *first = mFirstPart;
    if (!first)
        first = this;
    int x = first->mPartPos[0];
    int y = first->mPartPos[1];
    int z = first->mPartPos[2];
    int direction = first->mVars[1];
    for (cXMTObject *part = first; part; part = part->mNextPart) {
        part->mPartOffset[0] = part->mPartPos[0] - x;
        part->mPartOffset[1] = part->mPartPos[1] - y;
        part->mPartOffset[2] = part->mPartPos[2] - z;
        part->mVars[1];
        CardinalRotateCoords(direction, part->mPartOffset[0], part->mPartOffset[1]);
    }
}

// Wii: UserCanPickup and UserCanDelete. Every part must allow it, from the first part on.
int cXMTObject::UserCanPickup()
{
    for (cXMTObject *part = GetFirstMultiTileObject(); part != 0; part = part->mNextPart) {
        if (!part->cXObject::UserCanPickup())
            return 0;
    }
    return 1;
}

int cXMTObject::UserCanDelete()
{
    for (cXMTObject *part = GetFirstMultiTileObject(); part != 0; part = part->mNextPart) {
        if (!part->cXObject::UserCanDelete())
            return 0;
    }
    return 1;
}

#ifdef NON_MATCHING
// The game's loop (bnel to the next part, j $31 with li 1, bnez back) ends in a branch in
// reorder mode, which tools/asm_filter.py refuses; the same open filter case as
// ObjectModule::IsValidObject and cXObject::Simulate's sprite-slot loop.
int cXMTObject::IsPartOfMe(cXObject *object)
{
    for (cXMTObject *part = GetFirstMultiTileObject(); part != 0; part = part->mNextPart) {
        if (part == object)
            return 1;
    }
    return 0;
}
#endif

// Wii: IsDynamic, through cXObject::GetTreeID, which tests the tree as an s16.
int cXMTObject::IsDynamic()
{
    return (s16)mSelector->GetFnTable()->HasFunction(8) != 0;
}

// Wii: GetNumTiles. The largest footprint of any part: the definition's word 0xB holds the
// x extent in its high byte and the y extent in its low byte, each one less than the count.
void cXMTObject::GetNumTiles(int &width, int &height)
{
    width = 1;
    height = 1;
    for (cXMTObject *part = GetFirstMultiTileObject(); part != 0; part = part->mNextPart) {
        s16 size = part->mDef[0xb];
        int x = (size >> 8) + 1;
        int y = (size & 0xff) + 1;
        if (x > width)
            width = x;
        if (y > height)
            height = y;
    }
}

// Wii: GetAnchorTile, the first part from this one whose definition's word 0x1D is positive.
cXObject *cXMTObject::GetAnchorTile()
{
    for (cXMTObject *part = this; part != 0; part = part->mNextPart) {
        s16 *def = part->mDef;
        if (def && def[0x1d] > 0)
            return part;
    }
    return 0;
}
