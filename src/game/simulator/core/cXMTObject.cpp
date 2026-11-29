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

cXMTObject::~cXMTObject()
{
    RemoveFromChain();
}

// Wii: RemoveFromChain. The lead part hands the chain to the next part; any other part is
// unlinked from its lead's list.
void cXMTObject::RemoveFromChain()
{
    if (!mFirstPart) {
        cXMTObject *next = mNextPart;
        for (cXMTObject *part = GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject())
            part->mFirstPart = next;
        if (next)
            next->mFirstPart = 0;
    } else {
        cXMTObject **link = &mFirstPart;
        while (*link) {
            if (*link == this)
                *link = mNextPart;
            else
                link = &(*link)->mNextPart;
        }
    }
    mNextPart = 0;
    mFirstPart = 0;
}

// The definition gives this part's place in the object; its word 0x38 is the third coordinate.
void cXMTObject::Initialize()
{
    cXObject::Initialize();
    ((const ObjDefinition *)GetDef())->GetMultiTileOffsets(&mPartPos[0], &mPartPos[1]);
    mPartPos[2] = GetDef()[0x38];
}

// Saves before version 0x3A have no offsets.
void cXMTObject::PostLoad(int version, Globs::TransitionType type)
{
    cXObject::PostLoad(version, type);
    if (version < 0x3A)
        AssignOffsets();
    if (IsDynamic())
        MergeInPlace();
}

// Every part runs its pick-up tree (entry point 10), then every part is picked up.
#ifdef NON_MATCHING
// The compiler gives the game's instructions, but the second loop ends in a reorder-mode branch
// and tools/asm_filter.py refuses it, as with IsPartOfMe above: evidence for the filter question.
void cXMTObject::Pickup()
{
    cXMTObject *first = GetFirstMultiTileObject();
    if (IsDynamic())
        RemoveFromDynamic();
    cXMTObject *part;
    for (part = first; part; part = part->GetNextMultiTileObject())
        part->RunTree((ObjEntryPoint)10, 0, 0);
    for (part = first; part; part = part->GetNextMultiTileObject())
        part->cXObject::Pickup();
}
#endif
