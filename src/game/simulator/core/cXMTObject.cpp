#include "game/GameData.h"
#include "common/ReconBuffer.h"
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

// Every part, and everything in its slots, runs the user-placement tree (entry point 11).
void cXMTObject::UserPlace(const FTilePt &tile, int level, cXObject *object, int slot)
{
    cXObject::UserPlace(tile, level, object, slot);
    for (cXMTObject *part = GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
        part->RunTree(kObjEntryUserPlacement, 0, 0);
        int count = part->CountObjectSlots();
        for (int i = 0; i < count; i++) {
            if (part->GetContainedObject(i))
                part->GetContainedObject(i)->RunTree(kObjEntryUserPlacement, 0, 0);
        }
    }
    if (IsDynamic())
        MergeInPlace();
}

// The same with the user-pickup tree (entry point 12); a set argument takes a dynamic object
// out of the dynamic list first.
void cXMTObject::UserPickup(bool a)
{
    if (a && IsDynamic())
        RemoveFromDynamic();
    for (cXMTObject *part = GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
        part->RunTree(kObjEntryUserPickup, 0, 0);
        int count = part->CountObjectSlots();
        for (int i = 0; i < count; i++) {
            if (part->GetContainedObject(i))
                part->GetContainedObject(i)->RunTree(kObjEntryUserPickup, 0, 0);
        }
    }
    cXObject::UserPickup(false);
}

// A part other than the lead resets the whole object through the lead. Each part is reset,
// the offsets are worked out again, and each part reruns its init tree; outside author mode a
// set argument also makes it simulate once.
void cXMTObject::Reset(bool a)
{
    if (mFirstPart) {
        mFirstPart->Reset(a);
        return;
    }
    cXMTObject *part;
    for (part = this; part; part = part->mNextPart)
        part->cXObject::Reset(a);
    AssignOffsets();
    for (part = this; part; part = part->mNextPart) {
        part->RunTree(kObjEntryInit, 0, 0);
        if (a && !_gd.IsAuthorMode())
            part->Simulate(0);
        part->UpdateSimFlags();
    }
}

// Wii: GetAverageLocation, the mean of the parts' locations.
FTilePt cXMTObject::GetAverageLocation() const
{
    FTilePt sum;
    sum.mX = 0;
    sum.mY = 0;
    const cXMTObject *part = this;
    if (mFirstPart)
        part = mFirstPart;
    int count = 0;
    for (; part; part = part->mNextPart) {
        FTilePt location = *(const FTilePt *)&part->mTileX;
        sum += location;
        count++;
    }
    sum.mX /= count;
    sum.mY /= count;
    return sum;
}

// After cXObject's own: the offset from the first part (the third word from version 0x3A),
// the part's position (from 0x28), then the first part's ID. A read joins the part to it.
void cXMTObject::ReconStream(ReconBuffer *buffer, int version, bool b)
{
    cXObject::ReconStream(buffer, version, b);
    buffer->ReconInt(&mPartOffset[0], 1);
    buffer->ReconInt(&mPartOffset[1], 1);
    if (version >= 0x3a)
        buffer->ReconInt(&mPartOffset[2], 1);
    if (version >= 0x28) {
        buffer->ReconInt(&mPartPos[0], 1);
        buffer->ReconInt(&mPartPos[1], 1);
        buffer->ReconInt(&mPartPos[2], 1);
    }
    s16 firstID = mFirstPart ? mFirstPart->GetID() : 0;
    buffer->Recon16(&firstID, 1);
    if (buffer->field_0xc == 0 && firstID != 0)
        SetLeader(GetObjectFromID(firstID)->GetMTObject());
}
// Each part tests its own tile, found from the first part's: the tile and level given are
// this part's, so the offset of this part comes off first.
// NON_MATCHING: 6 of 68 words (dr.ps1): the -= loads the tile's x into v1 and y into v0, the
// game the other way round; everything else matches. Tried: operator-= as -=, as x = x - y,
// returning void, through locals, y first (8); the offset as a named FTilePt, subtracted field by
// field, the level first (12), level = level - offset (6 each).
#ifdef NON_MATCHING
int cXMTObject::UserCanPlace(const FTilePt &tile, int level, cXObject *object, int slot)
{
    FTilePt where = tile;
    if (this != GetFirstMultiTileObject()) {
        where -= FTilePt(mPartOffset[0], mPartOffset[1]);
        level -= mPartOffset[2];
    }
    for (cXMTObject *part = GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
        FTilePt partTile = where;
        partTile += FTilePt(part->mPartOffset[0], part->mPartOffset[1]);
        if (!part->cXObject::UserCanPlace(partTile, level + part->mPartOffset[2], 0, 0))
            return 0;
    }
    return 1;
}
#endif

// The part with the Sim instance, when the object's own has none. A static object (not
// dynamic, not GUID 0x437 or 0x439, no shared-instance flag) takes the first part's that has
// one. With the flag (byte 9 of what definition word 0x60 points to) and a non-negative
// definition word 8, it takes the first part whose word 8 has the same magnitude.
// NON_MATCHING: 7 of 80 words (dr.ps1), all in the last loop: the instance takes a0 where the
// game has v1, the equality's xor has its operands the other way round, and the loop's entry
// branch is beql where the game has beqz. Tried: one instance variable for all three calls (24,
// with extra moves), abs as if/negate (37), the equality as a bool, an int, inline in the if (26)
// and with the group first (34).
#ifdef NON_MATCHING
IBaseSimInstance *cXMTObject::GetISimInstance()
{
    s16 *def = mDef;
    int group = def[8];
    int negative = (u32)group >> 31;
    u8 *extra = *(u8 **)&def[0x60];
    int shared;
    if (extra)
        shared = extra[9] != 0;
    else
        shared = 0;
    IBaseSimInstance *own = TreeSim::GetISimInstance();
    if (own)
        return own;
    if (!IsDynamic() && *(int *)&def[0xe] != 0x437 && *(int *)&def[0xe] != 0x439 && !shared) {
        for (cXMTObject *part = GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
            IBaseSimInstance *instance = part->TreeSim::GetISimInstance();
            if (instance)
                return instance;
        }
        return 0;
    }
    if (!shared)
        return 0;
    if (negative)
        return 0;
    for (cXMTObject *part = GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
        IBaseSimInstance *instance = part->TreeSim::GetISimInstance();
        int partGroup = part->mDef[8] >= 0 ? part->mDef[8] : -part->mDef[8];
        bool same = partGroup == (group < 0 ? -group : group);
        if (instance && same)
            return instance;
    }
    return 0;
}
#endif
