#include "game/simulator/core2/ObjTestSim.h"

// The stack object of a test is the leader of the object's interaction group.
void ObjTestSim::SetStackObject(cXObject *object)
{
    if (object)
        object = object->GetInteractionLeader();
    mStackObject = object;
}
