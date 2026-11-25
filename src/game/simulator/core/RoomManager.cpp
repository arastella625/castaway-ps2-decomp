#include "game/simulator/core/Lot.h"

// The room-change notices: the room (or every used room) is marked dirty, and so is the
// manager. On PS2 the score and lighting versions are the same code.

// Wii: RoomScoreChanged. A room ID not in the map changes nothing.
void RoomManager::RoomScoreChanged(int id)
{
    RoomMapIterator it = mRooms.find(id);
    if (it != mRooms.end()) {
        (*it).second->mDirty = 1;
        mDirty = 1;
    }
}

void RoomManager::RoomLightingChanged(int id)
{
    RoomMapIterator it = mRooms.find(id);
    if (it != mRooms.end()) {
        (*it).second->mDirty = 1;
        mDirty = 1;
    }
}

// Wii: AllRoomsLightingChanged and AllRoomsScoreChanged: every room in use.
void RoomManager::AllRoomsLightingChanged()
{
    RoomMapIterator it;
    for (it = mRooms.begin(); it != mRooms.end(); ++it) {
        Room *room = (*it).second;
        if (room->mUsed)
            room->mDirty = 1;
    }
    mDirty = 1;
}

void RoomManager::AllRoomsScoreChanged()
{
    RoomMapIterator it;
    for (it = mRooms.begin(); it != mRooms.end(); ++it) {
        Room *room = (*it).second;
        if (room->mUsed)
            room->mDirty = 1;
    }
    mDirty = 1;
}
