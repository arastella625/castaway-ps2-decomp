#include "game/simulator/core/Lot.h"
#include "game/simulator/core/cXObject.h"

// What a room is to the level: its room and its lighting group (game/unity on Wii). The three
// lookups are one body on the Wii too; EHouse gives them to the level and the instances.

inline s16 GetLightingGroup(const Room *room)
{
    return room->field_0xa;
}

void WallLocation(u32 id, bool a, s16 &room, s16 &group)
{
    group = id;
    room = id;
    RoomManager *manager = GetRoomManager();
    if (manager && VALIDROOMID(room)) {
        Room *found = manager->GetRoom(room);
        if (found)
            group = GetLightingGroup(found);
    }
}

void LightLocation(u32 id, bool a, s16 &room, s16 &group)
{
    group = id;
    room = id;
    RoomManager *manager = GetRoomManager();
    if (manager && VALIDROOMID(room)) {
        Room *found = manager->GetRoom(room);
        if (found)
            group = GetLightingGroup(found);
    }
}

void PortalRoom(u32 id, bool a, s16 &room, s16 &group)
{
    group = id;
    room = id;
    RoomManager *manager = GetRoomManager();
    if (manager && VALIDROOMID(room)) {
        Room *found = manager->GetRoom(room);
        if (found)
            group = GetLightingGroup(found);
    }
}

// The argument is the object the instance shows.
bool Hidden(u32 object)
{
    return ((cXObject *)object)->GetData(0x22) != 0;
}
