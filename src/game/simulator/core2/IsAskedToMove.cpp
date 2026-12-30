#include "game/simulator/core2/cXPerson.h"

// Wii: IsMoveOutOfWay, action 3 of the object that the Sims in the way are sent to.
static inline int IsMoveOutOfWay(const Interaction *action)
{
    if (action->GetStackObjectOutOfLine() == 0)
        return 0;
    if (*(int *)&action->GetStackObjectOutOfLine()->mSelector->GetDefinition()[0xe] != 0x7c4)
        return 0;
    return action->GetTreeTabEntryIndex() == 3;
}

int IsAskedToMove(cXPerson *person)
{
    int count = person->CountActions(true);
    while (count) {
        count--;
        if (IsMoveOutOfWay(person->GetIndAction(count, true)))
            return 1;
    }
    return 0;
}
