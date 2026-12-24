#include "game/simulator/core/Neighborhood.h"

#include "game/simulator/core/Family.h"
#include "game/simulator/core2/cXPerson.h"

// FindNeighborByType, inlined.
inline Neighbor *Neighborhood::FindNeighborByTypeInline(const ObjSelector *selector)
{
    Neighbor *found = 0;
    for (Neighbor **it = mNeighbors.begin(); it != mNeighbors.end(); ++it) {
        if (*it && (*it)->mSelector == selector && !found)
            found = *it;
    }
    return found;
}

static inline void CopyMotives(Motives *to, Motives *from)
{
    for (int i = 0; i < 16; i++) {
        to->mMotives[i] = from->mMotives[i];
        to->mOldMotives[i] = from->mOldMotives[i];
    }
}

// Wii's name. A Sim's motives go back to its neighbour when its family keeps them.
void Neighborhood::SavePersistentData(cXPerson *person)
{
    Neighbor *neighbor = FindNeighborByIDInline(person->GetPersonData(12));
    if (neighbor) {
        neighbor->mPersDataVersion = 9;
        Family *family = neighbor->GetFamilyInline();
        if (family && family->ShouldSerializeMotives())
            CopyMotives(&neighbor->mMotives, person->GetMotives());
    }
}

// Wii's name. A Sim that is new to the neighbourhood becomes a neighbour; one that is known gets its
// motives back, all but motive 11, or 50 for each when its family doesn't keep them.
void Neighborhood::LoadPersistentData(cXPerson *person)
{
    Neighbor *neighbor = FindNeighborByTypeInline(person->mSelector);
    if (neighbor == 0) {
        neighbor = AddNewNeighbor(person->mSelector);
        person->SetPersonData(12, neighbor->mID);
        person->SetNeighbor(neighbor);
        return;
    }
    person->SetNeighbor(neighbor);
    person->SetPersonData(12, neighbor->mID);
    int i;
    Family *family = neighbor->GetFamilyInline();
    if (family && family->ShouldSerializeMotives()) {
        Motives *from = &neighbor->mMotives;
        Motives *to = person->GetMotives();
        for (i = 0; i < 16; i++) {
            if (i != 11) {
                to->mMotives[i] = from->mMotives[i];
                to->mOldMotives[i] = from->mOldMotives[i];
            }
        }
    } else {
        for (i = 0; i < 16; i++) {
            if (i != 11)
                person->SetMotive(i, 50.0f);
        }
    }
}
