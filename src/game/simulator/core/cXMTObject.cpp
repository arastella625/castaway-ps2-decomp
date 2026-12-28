// The constructor's body is in cXMTObject.h, out of line here (0x2500B0).
#define CXMTOBJECT_CTOR_INLINE
#include "game/GameData.h"
#include "common/ReconBuffer.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"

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
inline int cXMTObject::IsDynamicInline()
{
    return (s16)mSelector->GetFnTable()->HasFunction(8) != 0;
}

int cXMTObject::IsDynamic()
{
    return IsDynamicInline();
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
inline void cXMTObject::RemoveFromChainInline()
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

void cXMTObject::RemoveFromChain()
{
    RemoveFromChainInline();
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
        SetLeaderInline(GetObjectFromID(firstID)->GetMTObject());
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
ISimInstance *cXMTObject::GetISimInstance()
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
    ISimInstance *own = TreeSim::GetISimInstance();
    if (own)
        return own;
    if (!IsDynamic() && *(int *)&def[0xe] != 0x437 && *(int *)&def[0xe] != 0x439 && !shared) {
        for (cXMTObject *part = GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
            ISimInstance *instance = part->TreeSim::GetISimInstance();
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
        ISimInstance *instance = part->TreeSim::GetISimInstance();
        int partGroup = part->mDef[8] >= 0 ? part->mDef[8] : -part->mDef[8];
        bool same = partGroup == (group < 0 ? -group : group);
        if (instance && same)
            return instance;
    }
    return 0;
}
#endif

void cXMTObject::SetLeader(cXMTObject *leader)
{
    SetLeaderInline(leader);
}

// Whether every part fits when this one goes to the tile. The error of the first part that doesn't
// is kept, but 0x1E and 0x1F give way to a later part's. Outside the author mode, a part of an
// object with more than one also needs the floor under it, unless its data 0x2A has bit 13:
// 0x14 when there is none.
int cXMTObject::CanPlace(const FTilePt &tile, int level, cXObject *object, int slot)
{
    if (object) {
        gPlacementError = 0x10;
        return 0;
    }
    FTilePt partTile;
    FTilePt base = tile;
    cXMTObject *part = mFirstPart;
    if (!part)
        part = this;
    base -= FTilePt(mPartOffset[0], mPartOffset[1]);
    level -= mPartOffset[2];
    if (GetFixedWorld()->OutOfBounds(CTilePt(base, 0))) {
        gPlacementError = 1;
        return 0;
    }
    int error = 0;
    for (; part; part = part->GetNextMultiTileObject()) {
        partTile = base;
        partTile += FTilePt(part->mPartOffset[0], part->mPartOffset[1]);
        PlacementSpec spec(partTile, level + part->mPartOffset[2], object, slot);
        if (!part->TestPlace(&spec)) {
            if (error == 0 || gPlacementError == 0x1e || gPlacementError == 0x1f)
                error = gPlacementError;
        } else if (!_gd.IsAuthorMode() && !Globs::pEORGlobals->field_0x414) {
            u8 flags = GetFixedWorld()->GetFlags(CTilePt(spec.mTile, 1));
            if (IsMultiTile() && (flags & 1) == 0 && !(part->GetData(0x2a) & 0x2000) && error == 0) {
                error = 0x14;
                break;
            }
        }
    }
    if (error) {
        gPlacementError = error;
        return 0;
    }
    return 1;
}

// FixedWorld.h's returns an int, and Turn's test needs the xor that inverting a bool leaves.
static inline bool IsOutOfBounds(const CTilePt &tile)
{
    return GetFixedWorld()->OutOfBounds(tile);
}

// Turns the whole object by this many steps of its definition's data 0x17, in eighths. If it
// doesn't fit there, and this part's tile is in bounds, it turns back. Then it is placed again
// if it fits.
void cXMTObject::Turn(int steps)
{
    FTilePt tile = GetLocationRef();
    int level = mLevel;
    Pickup();
    int turn = (mVars[0x17] * steps) & 7;
    if (turn) {
        cXMTObject *part = mFirstPart;
        if (!part)
            part = this;
        for (; part; part = part->GetNextMultiTileObject())
            part->SetData(1, (part->mVars[1] + turn) & 7);
        AssignOffsets();
        if (!CanPlace(tile, level, 0, 0) && !IsOutOfBounds(CTilePt(tile, 0))) {
            part = mFirstPart;
            if (!part)
                part = this;
            for (; part; part = part->GetNextMultiTileObject())
                part->SetData(1, (part->mVars[1] - turn) & 7);
            AssignOffsets();
        }
        if (CanPlace(tile, level, 0, 0))
            Place(tile, level, 0, 0);
    }
}

#ifdef NON_MATCHING
// Not compared: asm_filter.py refuses the loop. It is six instructions and gcc leaves the
// branch's delay slot to the assembler, as the game's does (a nop on each side of the bnez).
static inline void UpdateAllParts(cXMTObject *object)
{
    if (object->IsInWorldOutOfLine()) {
        for (object = object->GetFirstMultiTileObject(); object; object = object->GetNextMultiTileObject())
            object->UpdateDynAdjacency();
    }
}

void cXMTObject::UpdateAllAdjacecy()
{
    UpdateAllParts(this);
}

// Not compared: it ends with the same loop, inlined. Reads its own jump table, for FTilePt(int).
// Joins the objects of the same type on the four tiles next to this one.
void cXMTObject::MergeInPlace()
{
    if (IsInWorldOutOfLine()) {
        FTilePt location = GetLocationRef();
        int level = mLevel;
        ObjSelector *selector = mSelector;
        for (int direction = 0; direction < 8; direction += 2) {
            FTilePt tile = location;
            tile += FTilePt(direction);
            for (ObjectIterator it = ObjectsAtTile(tile, level); !it.finished(); ++it) {
                if ((*it)->mSelector == selector)
                    (*it)->GetMTObject()->MergeDynamic(this);
            }
        }
        if (IsInWorldOutOfLine()) {
            for (cXMTObject *part = GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject())
                part->UpdateDynAdjacency();
        }
    }
}

#endif

// The tile and the level are for this part; each other part goes to its offset from there, or is
// picked up where that is out of bounds. Then every part runs its placement tree (entry point 9).
void cXMTObject::Place(const FTilePt &tile, int level, cXObject *object, int slot)
{
    FTilePt partTile;
    FTilePt where = tile;
    cXMTObject *first = mFirstPart;
    if (!first)
        first = this;
    where -= FTilePt(mPartOffset[0], mPartOffset[1]);
    level -= mPartOffset[2];
    cXMTObject *part;
    for (part = first; part; part = part->GetNextMultiTileObject()) {
        partTile = where;
        partTile += FTilePt(part->mPartOffset[0], part->mPartOffset[1]);
        int partLevel = level + part->mPartOffset[2];
        if (GetFixedWorld()->OutOfBounds(CTilePt(partTile, 0)))
            part->cXObject::Pickup();
        else
            part->cXObject::Place(partTile, partLevel, object, slot);
    }
    SimObjectPlaced(GetISimInstance());
    for (part = first; part; part = part->GetNextMultiTileObject())
        part->RunTree((ObjEntryPoint)9, 0, 0);
    if (IsDynamic())
        MergeInPlace();
}

// The new parts face the way this object's first part does, and their positions in the object
// are worked out from where they stand. The unused tests are probably what is left of asserts.
void cXMTObject::MergeDynamic(cXMTObject *other)
{
    if (IsDynamic())
        other->IsDynamic();
    IsInWorldOutOfLine();
    cXMTObject *first = GetFirstMultiTileObject();
    cXMTObject *otherFirst = other->GetFirstMultiTileObject();
    if (first != otherFirst) {
        cXMTObject **link = &mNextPart;
        while (*link)
            link = &(*link)->mNextPart;
        *link = otherFirst;
        FTilePt location = first->GetLocationRef();
        FTilePt offset(first->mPartOffset[0], first->mPartOffset[1]);
        int direction = first->mVars[1];
        for (cXMTObject *part = otherFirst; part; part = part->mNextPart) {
            part->mFirstPart = first;
            part->SetData(1, direction);
            FTilePt tile = part->GetLocationRef();
            tile -= location;
            tile += offset;
            part->mPartOffset[0] = tile.mX >> 4;
            part->mPartOffset[1] = tile.mY >> 4;
            part->mPartPos[0] = part->mPartOffset[0];
            part->mPartPos[1] = part->mPartOffset[1];
            CardinalRotateCoords(-direction, part->mPartPos[0], part->mPartPos[1]);
        }
        otherFirst->mFirstPart = first;
    }
}

#ifdef NON_MATCHING
// 115 of 136 words are the game's at 0x200900. The game writes the tile's y and level through
// its address, kept in s4, and ours straight to the stack, so the bits have s4 and not s5.
// Tried: ObjectsAtTile returning the temporary, a local made in five ways, the tile by value,
// and one ObjectsAtTile over another. Reads its own jump table, for FTilePt(int).
// Bit 0 is ahead of the part, and the bits go round in eighths.
void cXMTObject::UpdateDynAdjacency()
{
    if (IsInWorldOutOfLine()) {
        s16 adjacent = 0;
        for (int i = 0; i < 8; i++) {
            int direction = (i + mVars[1]) & 7;
            FTilePt tile = GetLocationRef();
            tile += FTilePt(direction);
            for (ObjectIterator it = ObjectsAtTile(tile, mLevel); !it.finished(); ++it) {
                if (IsPartOfMe(*it))
                    adjacent |= 1 << i;
            }
        }
        s16 params[4] = {adjacent};
        RunTree((ObjEntryPoint)8, 0, params);
    }
}
#endif

// Every part of a multi-tile object is lit together, unless it is a dynamic one.
void cXObject::SetHilite(int hilite)
{
    hilite &= 0x1f;
    if (IsMultiTile()) {
        cXMTObject *object = GetMTObject();
        if (object->IsDynamicInline()) {
            if ((mMiscFlags & 0x1f) != hilite)
                mMiscFlags = (mMiscFlags & ~0x1f) | hilite;
        } else {
            for (cXMTObject *part = object->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
                if ((part->mMiscFlags & 0x1f) != hilite)
                    part->mMiscFlags = (part->mMiscFlags & ~0x1f) | hilite;
            }
        }
    } else {
        if ((mMiscFlags & 0x1f) != hilite)
            mMiscFlags = (mMiscFlags & ~0x1f) | hilite;
    }
}

// Wii: IsDynamic is called and its answer dropped.
void cXMTObject::RemoveFromDynamic()
{
    IsDynamicInline();
    cXMTObject *other = GetFirstMultiTileObject();
    if (other == this)
        other = GetNextMultiTileObject();
    RemoveFromChainInline();
    if (other)
        other->UpdateAllAdjacecy();
    if (IsInWorldOutOfLine())
        UpdateAllAdjacecy();
}
