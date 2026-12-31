// The game calls CTilePt's out-of-line copies from here.
#define CTILEPT_DECLARE_ONLY
#include "base/core/engine/dependencies/EAHeap.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"

// Wii: what GetLightingParameters returns. Only the field read here is known.
struct LightingParameters {
    u32 pad_0x0[3];
    f32 mOutsideAmbient; // 0x0c  name ours
};

// Wii's names. RoomScoreConstants::UpdateConstants (0x1B8700) reads them from the tuning tables.
extern f32 sLightContributionFactor; // 0x4923D8
extern f32 sAreaScoreClip;           // 0x510594
extern f32 sAreaScoreLowLimit;       // 0x510598
extern f32 sAreaScoreRange;          // 0x51059C
extern f32 sLightScoreLowLimit;      // 0x5105A0
extern f32 sLightScoreRange;         // 0x5105A4
extern f32 sEffectiveAreaLowClip;    // 0x5105A8
extern f32 sEffectiveAreaHighClip;   // 0x5105AC
extern f32 sRoomImpactMultiplier;    // 0x5105B0
extern f32 sOutdoorBadMultiplier;    // 0x5105B4
extern f32 sOutdoorGoodMultiplier;   // 0x5105B8
extern f32 sFloorScoreRange;         // 0x5105CC
extern f32 sFloorScoreLowLimit;      // 0x5105D0
extern f32 sWallScoreRange;          // 0x5105D4
extern f32 sWallScoreLowLimit;       // 0x5105D8

// Wii: RoomManager::GetOutsideAmbientLevel, inlined on PS2. All of it by day, half in the hours of dawn and
// dusk, none at night.
static inline f32 GetOutsideAmbientLevel()
{
    f32 level;
    switch (GetSimulator()->GetTimeOfDay()) {
    case 2:
        level = 0.0f;
        break;
    case 0:
    default:
        level = 1.0f;
        break;
    case 1:
    case 3:
        level = 0.5f;
        break;
    }
    return Globs::pLightingParameters->mOutsideAmbient * level;
}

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

// Wii's name. More light the more of the room's tiles have a window or a door in them: 1 to 1.25.
f32 Room::GetAmbientLightMultiplier()
{
    f32 windows = 0.0f;
    eastl::vector<CTilePt, eastl::allocator> &tiles = mTiles;
    for (CTilePt *it = tiles.begin(); it != tiles.end(); it++) {
        int id = GetObjectModule()->GetTileObjectID(*it);
        cXObject *object = GetObjectModule()->GetObjectFromID(id);
        if (object && object->GetType() == 8)
            windows += 1.0f;
    }
    f32 area = field_0x54 / 2;
    f32 share = windows / area;
    share = share >= 0.0f ? share <? 1.0f : 0.0f;
    return BlendFloat(share, 1.0f, 1.25f);
}

// Wii's name. Turns what CollectTileStats and CollectObjectStats counted into the room's light, 0 to 1, and
// its score, -100 to 100: outdoors the objects' alone, indoors the area, the light, the objects for the
// area, and how much of the floor and the walls is covered.
void Room::ComputeRoom()
{
    if (IsOutside()) {
        mAmbientLight = GetOutsideAmbientLevel();
        mBasicScore = field_0x5c[5] * sOutdoorGoodMultiplier + field_0x5c[4] * sOutdoorBadMultiplier;
        return;
    }
    f32 lamps = field_0x5c[2];
    lamps *= 0.01f;
    f32 tiles = GetArea();
    lamps /= tiles;
    lamps *= sLightContributionFactor;
    f32 outside = GetOutsideAmbientLevel();
    f32 sun = field_0x5c[1];
    sun *= 0.01f;
    f32 sunTiles = GetArea();
    sun /= sunTiles;
    sun *= outside;
    sun *= sLightContributionFactor;
    if (sun > outside)
        sun = outside;
    f32 light = sun + lamps;
    if (light < 0.01f)
        light = 0.0f;
    else if (light > 0.99f)
        light = 1.0f;
    mAmbientLight = light;
    f32 area = GetArea();
    if (area > sAreaScoreClip)
        area = sAreaScoreClip;
    area /= sAreaScoreClip;
    area *= sAreaScoreRange;
    area += sAreaScoreLowLimit;
    f32 lightScore = mAmbientLight;
    lightScore *= sLightScoreRange;
    lightScore += sLightScoreLowLimit;
    f32 effective = GetArea();
    if (effective < sEffectiveAreaLowClip)
        effective = sEffectiveAreaLowClip;
    else if (effective > sEffectiveAreaHighClip)
        effective = sEffectiveAreaHighClip;
    f32 objects = field_0x5c[4];
    objects *= sRoomImpactMultiplier;
    objects /= effective;
    f32 floor = field_0x58;
    floor /= field_0x54;
    floor *= sFloorScoreRange;
    floor += sFloorScoreLowLimit;
    f32 walls = field_0x80;
    walls /= field_0x7c;
    walls *= sWallScoreRange;
    walls += sWallScoreLowLimit;
    mBasicScore = area + lightScore + objects + floor + walls;
    if (mBasicScore < -100.0f)
        mBasicScore = -100.0f;
    else if (mBasicScore > 100.0f)
        mBasicScore = 100.0f;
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
