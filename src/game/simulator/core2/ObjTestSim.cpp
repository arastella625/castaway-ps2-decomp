#include "game/simulator/core2/ObjTestSim.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core2/InteractionList.h"

// The stack object of a test is the leader of the object's interaction group.
void ObjTestSim::SetStackObject(cXObject *object)
{
    if (object)
        object = object->GetInteractionLeader();
    mStackObject = object;
}

void ObjTestSim::SetupInteractionColors(Interaction *action, s16 color)
{
    action->SetHidden(color == 1);
    action->SetDisabled(color == 2);
}

// How many interactions the check tree put in the menu; it adds the action itself when the tree
// added none and left it available.
int ObjTestSim::RunMenuCheckTree(InteractionList &menu, Interaction &action)
{
    sInteraction = &action;
    int before = menu.size();
    TestInteraction(&action, false, false, true, 0);
    if (before == menu.size() && !action.GetHidden() && action.GetAvailable())
        menu.push_back(action);
    return menu.size() - before;
}

int ObjTestSim::IsMenuInProgress()
{
    return IsMenuInProgressInline();
}
