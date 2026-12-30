#include "game/simulator/core2/ObjTestSim.h"
#include "game/simulator/core/Interaction.h"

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
