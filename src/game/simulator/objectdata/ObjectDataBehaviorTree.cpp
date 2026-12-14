#include "game/simulator/core/Behavior.h"
#include "game/simulator/utility/StringBuffer.h"

// The base class's own bodies, in objectdata's unit (Behavior.cpp has the interpreter's side).
// The same two bodies as ObjectDataSlotDescList's, with the name at +0xC.

int ObjectDataBehaviorTree::GetResourceName(StringBuffer &name) const
{
    const StringBuffer &mine = *(const StringBuffer *)mResourceName;
    if (mine.length() == 0)
        return 0;
    name.copy(mine);
    return 1;
}

int ObjectDataBehaviorTree::SetResourceName(const StringBuffer &name)
{
    ((StringBuffer *)mResourceName)->copy(name);
    return 1;
}
