// The game calls CTilePt's and the tree iterator's members here.
#define CTILEPT_DECLARE_ONLY
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core2/DiagonalMap.h"

// The two maps are plain storage in the class, so they are built and destroyed by hand here.
typedef eastl::map<u16, Room *, eastl::less<u16>, eastl::allocator> Rooms;

static inline Rooms &RoomsOf(RoomManager *manager)
{
    return *(Rooms *)&manager->mRooms;
}

RoomManager::RoomManager()
{
    eastl::allocator allocator;
    new (&mRooms) Rooms(allocator);
    new (&mDiagonals) DiagonalMap(eastl::allocator());
    mDirty = 0;
    pad_0x3c = 0;
    mOutsideScore = 0;
    field_0x44 = 0;
    sRoomMgr = this;
}

RoomManager::~RoomManager()
{
    sRoomMgr = 0;
    RoomMapIterator it;
    for (it = mRooms.begin(); it != mRooms.end(); ++it)
        delete (*it).second;
    RoomsOf(this).clear();
    DiagonalsOf(this).clear();
    DiagonalsOf(this).~DiagonalMap();
    RoomsOf(this).~Rooms();
}
