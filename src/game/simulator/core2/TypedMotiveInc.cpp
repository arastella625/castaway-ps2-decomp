#include "game/simulator/core2/TypedMotiveInc.h"

#include "game/simulator/core2/cXPerson.h"

int TypedMotiveInc::ShouldMotiveBeApplied(cXPerson *person)
{
    if (person->IsSleeping() && !GetAffectSleepingSims())
        return 0;
    if (((person->IsAdult() || person->IsChimp()) && GetAffectPerson())
        || (person->IsDog() && GetAffectDog()) || (person->IsCat() && GetAffectCat()))
        return 1;
    return 0;
}
