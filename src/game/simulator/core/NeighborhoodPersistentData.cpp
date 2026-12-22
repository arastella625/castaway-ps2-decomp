#include "game/simulator/core/Neighborhood.h"

#include "game/simulator/core/Family.h"
#include "game/simulator/core2/cXPerson.h"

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
