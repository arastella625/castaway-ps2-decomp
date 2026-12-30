#include "game/simulator/core/cAudioInfo.h"

#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"

// A person's own data in tenths, so a skill of 1000 is 100.
#define PERSON_DATA(index)                                          \
    if (person)                                                     \
        return neighbor->GetNeighborPersonData(index) / 10;         \
    return 0

// Wii's comparison of the two people functions is IsChild; PS2 asks for a chimp and says 2.
int cAudioInfo::GetObjectData(int id, int param)
{
    cXObject *object = GetObjectModule()->GetObjectFromID(id);
    if (!object)
        return 0;
    cXPerson *person = object->GetPerson();
    if (!person)
        return 0;
    Neighbor *neighbor = person->GetNeighbor();
    switch (param) {
    case 0:
        if (person) {
            if (person->IsChimp())
                return 2;
            return person->IsFemale();
        }
        return 0;
    case 1:
        return person ? person->IsAdult() : 0;
    case 2:
        PERSON_DATA(9);
    case 3:
        PERSON_DATA(8);
    case 5:
        PERSON_DATA(0xe);
    case 6:
        PERSON_DATA(0xa);
    case 7:
        PERSON_DATA(0xb);
    case 8:
        PERSON_DATA(0xc);
    case 9:
        PERSON_DATA(0xd);
    case 10:
        PERSON_DATA(0xf);
    case 11:
        PERSON_DATA(0x10);
    case 12:
        PERSON_DATA(0x11);
    case 4:
        return GetSimulator()->GetGlobal(0);
    case 13:
        if (object) {
            Room *room = GetRoomManager()->GetRoom(object->GetRoom());
            if (room)
                return room->GetArea();
        }
        return 100;
    case 14:
        if (person)
            return (int)(person->GetMotive(3) * 0.1f);
        return 0;
    case 15:
        PERSON_DATA(1);
    case 16:
        PERSON_DATA(2);
    case 17:
        PERSON_DATA(3);
    case 18:
        PERSON_DATA(4);
    case 19:
        PERSON_DATA(5);
    case 20:
        PERSON_DATA(6);
    }
    return 0;
}
