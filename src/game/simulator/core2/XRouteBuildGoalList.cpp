#include "game/simulator/core2/cXPerson.h"

#include "game/simulator/core/Lot.h"

// Wii's name; the start's room is looked up inline.
static inline Room *FindRoom(RoomManager *manager, u16 id)
{
    if (VALIDROOMID(id)) {
        RoomMapIterator it = manager->mRooms.find(id);
        if (it != manager->mRooms.end())
            return (*it).second;
    }
    return 0;
}

// Through a halfword argument, the way the game loads the value.
static inline void SetPersonWord(cXPerson *person, int index, s16 value) { person->mPersonData[index] = value; }

// In a room of more than 250 tiles the search step is 8 instead of 0x30. Person data 0x21 has
// the route's footprint while the goals are made, and data 1 is put back afterwards.
void XRoute::BuildGoalList()
{
    ChooseStartingPoint();
    cXPerson *person = mStart->GetPerson();
    if (person) {
        Room *room = FindRoom(RoomManager::GetRoomManager(), person->GetRoom());
        if (room && room->field_0x54 / 2 > 250)
            field_0xa0 = 8;
    }
    s16 data = mStart->GetData(1);
    if (person)
        SetPersonWord(person, 0x21, field_0x9c);
    ConstructGoals();
    if (person)
        SetPersonWord(person, 0x21, 0);
    mStart->SetData(1, data);
}
