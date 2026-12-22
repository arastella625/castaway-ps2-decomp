// The game calls CTilePt's out-of-line copies from here.
#define CTILEPT_DECLARE_ONLY
#include "base/core/engine/dependencies/EAHeap.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"

inline void Room::operator delete(void *room) { MainHeap()->Free(room); }

Room::Room(u16 id, RoomManager *manager)
    : mEnclosed(0), mRoofed(0), mID(id), field_0xa(0), mTiles(eastl::allocator()),
      field_0x1c(eastl::allocator()), mPartition(eastl::allocator()), mIntensityScale(1.0f),
      mIntensityScaled(0), field_0x98(0), field_0xa0((int)manager)
{
    Clear();
}

Room::~Room()
{
    Clear();
    ClearPartition();
}

void Room::Clear()
{
    mUsed = 0;
    field_0x54 = 0;
    field_0x5c[0] = 0;
    field_0x5c[1] = 0;
    field_0x5c[2] = 0;
    field_0x5c[3] = 0;
    field_0x5c[4] = 0;
    field_0x5c[5] = 0;
    field_0x5c[6] = 0;
    field_0x5c[7] = 0;
    field_0x58 = 0;
    field_0x7c = 0;
    field_0x80 = 0;
    mBasicScore = 0.0f;
    mAmbientLight = 0.0f;
    mOutsideKnown = 0;
    mOutside = 0;
    field_0xa4 = 0;
    field_0xa8 = 0;
    field_0x9c = 0;
    mDirty = 1;
    field_0x50 = 0.0f;
    field_0x1c.clear();
}

int Room::IsTileInRoom(const CTilePt &tile)
{
    eastl::vector<CTilePt, eastl::allocator> &tiles = mTiles;
    for (CTilePt *it = tiles.begin(); it != tiles.end(); it++) {
        if (*it == tile)
            return 1;
    }
    return 0;
}

// Works it out once: bit 2 of the flags of the first tile the world still has in this room. A
// room with no such tile is outside when it is a single tile.
int Room::IsOutside()
{
    if (!mUsed)
        return 0;
    if (!mOutsideKnown) {
        for (CTilePt *it = mTiles.begin(); it != mTiles.end(); it++) {
            if (GetFixedWorld()->GetRoom(*it) == mID) {
                int flags = GetFixedWorld()->GetFlags(*it);
                mOutside = (flags >> 2) & 1;
                mOutsideKnown = 1;
                break;
            }
        }
        if (!mOutsideKnown) {
            if (mTiles.size() == 1)
                mOutside = 1;
            else
                mOutside = 0;
            mOutsideKnown = 1;
        }
    }
    return mOutside;
}

void Room::SetOverheadLights(bool on)
{
    if (!IsOutside() && field_0x98 != on && !field_0x9c) {
        field_0x98 = on;
        if (!field_0xa4 && mAmbientLight < 0.8f)
            GetRoomManager()->RoomLightingChangedInline(mID);
    }
}

// The people in the room, ghosts left out.
int Room::GetPeopleCount()
{
    int count = 0;
    ObjectModule *module = GetObjectModule();
    int people = module->mPeople.size();
    for (int i = 0; i < people; i++) {
        cXPerson *person = module->mPeople[i];
        if (!person->IsGhost() && person->mCurrentRoom == mID)
            count++;
    }
    return count;
}

void RoomManager::UpdateRooms()
{
    if (mDirty) {
        ComputeRooms();
        GetHouse()->PrepareForBudgetWindow();
    }
}

void RoomManager::ClearRoomPartitions()
{
    RoomMapIterator it;
    for (it = mRooms.begin(); it != mRooms.end(); ++it)
        (*it).second->ClearPartition();
}

// The rooms are deleted, and then the map's nodes with a temporary that takes them.
void RoomManager::ResetRoomManager()
{
    typedef eastl::map<u16, Room *, eastl::less<u16>, eastl::allocator> Rooms;
    if (mRooms.mSize) {
        RoomMapIterator it;
        for (it = mRooms.begin(); it != mRooms.end(); ++it)
            delete (*it).second;
        Rooms old = Rooms(eastl::allocator());
        old.swap(*(Rooms *)&mRooms);
    }
}

void RoomManager::SetRoomIntensityScale(int id, bool others, f32 scale)
{
    RoomManager *manager = RoomManager::GetRoomManager();
    const RoomMap &rooms = manager->mRooms;
    for (RoomMapConstIterator it = rooms.begin(); it != rooms.end(); ++it) {
        Room *room = GetRoom(it);
        if (room && room->mUsed) {
            if ((room->GetRoomID() == id && !others) || (room->GetRoomID() != id && others))
                room->SetRoomIntensityScale(EVec3(scale));
        }
    }
}

// Not matched: 63 of the game's 79 words line up. The game keeps four delay slots empty that ours
// fills from the block that writes the scale. Tried: the Wii's operator[] as an inline (moves the
// room out of a1), a pointer to the parts, a union, the scales outside the loop.
#ifdef NON_MATCHING
void RoomManager::SetRoomIntensityColorScale(int id, bool others, int colour, f32 scale)
{
    RoomManager *manager = RoomManager::GetRoomManager();
    const RoomMap &rooms = manager->mRooms;
    for (RoomMapConstIterator it = rooms.begin(); it != rooms.end(); ++it) {
        Room *room = GetRoom(it);
        if (room && room->mUsed) {
            if ((room->GetRoomID() == id && !others) || (room->GetRoomID() != id && others)) {
                EVec3 scales;
                scales = room->mIntensityScale;
                (&scales.x)[colour] = scale; // Wii: EVec3::operator[]
                room->SetRoomIntensityScale(scales);
            }
        }
    }
}
#endif

inline Room *RoomManager::GetRoomInline(u16 id)
{
    if (VALIDROOMID(id)) {
        RoomMapIterator it = mRooms.find(id);
        if (it != mRooms.end())
            return (*it).second;
    }
    return 0;
}

Room *RoomManager::GetRoom(u16 id)
{
    if (VALIDROOMID(id)) {
        RoomMapIterator it = mRooms.find(id);
        if (it != mRooms.end())
            return (*it).second;
    }
    return 0;
}

// Nothing is left of the loop's body on PS2: the Wii build gives each room of the same lighting
// group the new one, and PS2's rooms keep no group.
void RoomManager::ChangeLightingGroup(u16 id, u16 group)
{
    Room *found = GetRoomInline(id);
    if (found) {
        RoomMapIterator it;
        for (it = mRooms.begin(); it != mRooms.end(); ++it)
            Room *room = (*it).second;
    }
}
