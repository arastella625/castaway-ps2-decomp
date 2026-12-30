#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"

// True when a Sim may pick one of the object's interactions without being told to.
bool cXObject::CanChooseAutonomously()
{
    if (GetType() == 7 || !IsInteractionLeader())
        return false;
    TreeTab *table = GetSelector()->GetTreeTab();
    if (table == 0)
        return false;
    for (int i = 0; i < table->CountEntries(); i++) {
        TreeTableEntry *entry = (TreeTableEntry *)table->GetNthEntry(i);
        if (!entry->GetManualOnly() && !entry->GetDebugOnly())
            return true;
    }
    return false;
}
