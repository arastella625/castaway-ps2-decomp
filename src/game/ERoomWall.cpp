#define CTILEPT_DECLARE_ONLY
#include "game/ERoomWall.h"
#include "game/simulator/core/Lot.h"

ERoomWall::~ERoomWall()
{
    NLIteratorPtrType *node = mParts.Head();
    while (node) {
        EIWallPart *part = TNodeList<EIWallPart *>::GetValue(node);
        node = node->mNext;
        part->SafeDelete();
    }
    mParts.RemoveAll();
}

void ERoomWall::SafeDelete()
{
    delete this;
}

bool ERoomWall::IsWallsOpaque(int context)
{
    return mOpaque[context];
}

// A run with no pieces lets the view through.
bool ERoomWall::CalWallsOpaque(int context)
{
    NLIteratorPtrType *node = mParts.Head();
    if (!node)
        return mOpaque[context] = false;
    mOpaque[context] = true;
    while (node) {
        if (!TNodeList<EIWallPart *>::GetValue(node)->IsOpaque()) {
            mOpaque[context] = false;
            break;
        }
        node = node->mNext;
    }
    return mOpaque[context];
}

int ERoomWall::CountWalls()
{
    int count = 0;
    NLIteratorPtrType *node = mParts.Head();
    while (node) {
        if (TNodeList<EIWallPart *>::GetValue(node))
            count++;
        node = node->mNext;
    }
    return count;
}

void EFenceWall::SafeDelete()
{
    delete this;
}

bool EFenceWall::IsWallsOpaque(int context)
{
    return false;
}

bool EFenceWall::CalWallsOpaque(int context)
{
    return mOpaque[context];
}

// 0x31BC08. A diagonal tile has a room on each side, and the wall's side picks one.
ERoomWall::ERoomWall(int segment, int side, CTilePt &tile, bool addPart) : mParts(true)
{
    TileWalls walls = GetFixedWorld()->GetWall(tile);
    mStart = tile;
    mEnd = tile;
    mSegment = segment;
    mSide = side;
    mOpaque[0] = false;
    mOpaque[1] = false;
    mShortDist[0] = 10000.0f;
    mShortDist[1] = 10000.0f;
    u16 room = GetFixedWorld()->GetRoom(mStart);
    RoomManager *rooms = GetRoomManager();
    if (room == 0xfffb) {
        Room *a, *b;
        int sideA, sideB;
        rooms->ResolveDiagonal(mStart, &a, &b, &sideA, &sideB);
        if (side == 1) {
            mRoom = sideA == 1 ? a->GetRoomID() : b->GetRoomID();
        } else if (side == 3) {
            mRoom = sideA == 3 ? a->GetRoomID() : b->GetRoomID();
        } else if (side == 2) {
            mRoom = sideA == 4 ? a->GetRoomID() : b->GetRoomID();
        } else if (side == 4) {
            mRoom = sideA == 2 ? a->GetRoomID() : b->GetRoomID();
        }
    } else {
        mRoom = room;
    }
    if (!addPart)
        return;
    mParts.AddTail(new EIWallPart(walls, segment, side, tile));
}

// Whether the run is on that segment and has both tiles.
int ERoomWall::HasSegment(int segment, CTilePt &a, CTilePt &b) const
{
    if (mSegment != segment)
        return 0;
    if (mStart == mEnd && a == b && a == mStart)
        return 1;
    int dir = CTilePt::GetTileDirection(mStart, mEnd);
    CTilePt tile(mStart);
    bool foundA = false;
    bool foundB = false;
    tile = tile + CTilePt::sDirections[dir];
    while (tile != mEnd) {
        if (!foundA && tile == a)
            foundA = true;
        if (!foundB && tile == b)
            foundB = true;
        tile = tile + CTilePt::sDirections[dir];
    }
    if (!foundA && tile == a)
        foundA = true;
    if (!foundB && tile == b)
        foundB = true;
    if (foundA && foundB)
        return 1;
    return 0;
}

// Wii: IsDoorStyle and IsWindowStyle, functions there.
static inline int IsDoorStyle(int style)
{
    return style == 3 || style == 5 || style == 6 || style == 0xf || style == 0x17;
}
static inline int IsWindowStyle(int style)
{
    return style == 0x16;
}

// Returns what the door or window cost, and leaves the wall when there is one. A diagonal with no
// floor of its own leaves the floor of the side below it.
int ERoomWall::DeleteWallAtTile(CTilePt &tile)
{
    cFixedWorld *world = GetFixedWorld();
    CTilePt unused;
    TileWalls walls = world->GetWall(tile);
    walls.HasWall(mSegment);
    int cost = 0;
    int style = walls.GetStyle(mSegment);
    if (IsDoorStyle(style) || IsWindowStyle(style)) {
        if (ERoom::KillArchitecturalObject(tile, mSegment, cost, false))
            return cost;
    }
    if (mSegment == 0x10 || mSegment == 0x20) {
        if (world->GetFloor(tile) == 0xff)
            world->SetFloor(tile, (FloorPattern)walls.GetFloorValue(mSegment == 0x10 ? 4 : 3));
    }
    walls.RemoveWall(mSegment);
    world->SetWall(tile, walls);
    return cost;
}

void ERoomWall::RemoveWallsFromWorld()
{
    int dir = CTilePt::GetTileDirection(mStart, mEnd);
    CTilePt tile(mStart);
    DeleteWallAtTile(tile);
    tile = tile + CTilePt::sDirections[dir];
    if (mStart != mEnd) {
        while (tile != mEnd) {
            DeleteWallAtTile(tile);
            tile = tile + CTilePt::sDirections[dir];
        }
        DeleteWallAtTile(tile);
    }
}

// 0x31A158. How near the house is to its limits, 1 at any of them: 20 rooms, room number 39,
// 1000 wall tiles or 500 runs. The count is the number of rooms.
float ERoomWall::GetWallMeterValue(int &count)
{
    RoomManager *manager = GetRoomManager();
    int rooms = manager->GetNumRooms();
    count = rooms;
    f32 roomValue = rooms * 0.05f;
    f32 idValue = manager->GetMaxRoomId() * (1.0f / 39.0f);
    f32 tileValue = m_tileCount * 0.001f;
    f32 wallValue = m_wallCount * 0.002f;
    return roomValue >? (idValue >? (tileValue >? wallValue));
}
