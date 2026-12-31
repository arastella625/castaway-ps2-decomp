// The game calls CTilePt's and the tree iterator's members here.
#define CTILEPT_DECLARE_ONLY
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core2/DiagonalMap.h"
#include "game/simulator/core2/RoomScoreConstants.h"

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
    mLightsReady = 0;
    mOutsideScore = 0;
    mOutsideObjectScore = 0.0f;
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

// Wii's name. There is nothing to do here.
void RoomManager::InitLights()
{
}

extern int sConstantsLoaded; // 0x4923DC  Wii's name, a static of ComputeRooms

// Wii's name. Works out the light and score of each room that has changed, the score outdoors, and simulator
// global 0x1b: the area indoors.
void RoomManager::ComputeRooms()
{
    if (!sConstantsLoaded) {
        sTheClient.UpdateConstants();
        sConstantsLoaded = 1;
    }
    if (!mLightsReady) {
        InitLights();
        mLightsReady = 1;
    }
    int area = 0;
    RoomMapConstIterator it;
    for (it = mRooms.begin(); it != mRooms.end(); ++it) {
        Room *room = (*it).second;
        if (room && room->mUsed && room->mDirty) {
            f32 light = room->GetAmbientLight();
            room->Clear();
            room->mDirty = 0;
            room->mUsed = 1;
            const eastl::vector<CTilePt, eastl::allocator> &tiles = room->mTiles;
            const CTilePt *tile = tiles.begin();
            if (tile != tiles.end()) {
                room->field_0x9c = 0;
                for (; tile != tiles.end(); ++tile) {
                    room->CollectTileStats(*tile);
                    room->CollectObjectStats(ObjectIterator(*tile, ObjectIterator::kAll));
                }
            }
            room->ComputeRoom();
            if (light != room->GetAmbientLight())
                RoomManager::GetRoomManager()->RoomLightingChangedInline(room->GetRoomID());
        }
        if (room && room->mUsed && !room->IsOutside())
            area += room->GetArea();
    }
    mOutsideObjectScore = 0.0f;
    for (it = mRooms.begin(); it != mRooms.end(); ++it) {
        Room *room = (*it).second;
        if (room && room->mUsed && room->IsOutside())
            mOutsideObjectScore += room->mBasicScore;
    }
    mOutsideScore = mOutsideObjectScore / sOutdoorObjectDivisor;
    switch (GetSimulator()->GetTimeOfDay()) {
    case 0:
        mOutsideScore += sOutdoorDaylightBonus;
        break;
    case 2:
        mOutsideScore += sOutdoorNightBonus;
        break;
    case 1:
    case 3:
        mOutsideScore += sOutdoorDawnDuskBonus;
        break;
    }
    if (mOutsideScore < -100.0f)
        mOutsideScore = -100.0f;
    else if (mOutsideScore > 100.0f)
        mOutsideScore = 100.0f;
    GetSimulator()->SetGlobal(0x1b, area);
    mDirty = 0;
}
