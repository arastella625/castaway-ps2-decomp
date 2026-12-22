// The game calls Interaction's destructor here.
#define INTERACTION_DECLARE_ONLY
#include "game/simulator/core2/cXPerson.h"

#include "game/simulator/core/Interaction.h"

// Wii's name. The queued actions go from the back, then the current one; false at the first
// that won't go.
bool cXPerson::CancelAllActions()
{
    for (int i = CountActions(false) - 1; i >= 0; i--) {
        if (!RemoveAction(GetIndAction(i, false)->GetID()))
            return false;
    }
    Interaction current(*GetCurrentAction());
    if (!RemoveAction(current.GetID()))
        return false;
    return true;
}
