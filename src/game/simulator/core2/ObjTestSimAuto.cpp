#include "game/simulator/core2/ObjTestSim.h"

#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/ITreeTableEntry.h"
#include "game/simulator/core2/InteractionList.h"
#include "game/simulator/core2/cXPerson.h"

// The object's actions that the Sim may choose by itself: those for its kind of Sim, for a
// visitor if it is one, and with a threshold its person data 0x11 reaches. For an object that is
// a Sim, joining what that Sim does now comes last.
void ObjTestSim::AppendInteractionsForAuto(InteractionList &list)
{
    if (mStackObject->IsMultiTile() && mStackObject->mDef[8] > 0)
        return;
    TreeTab *table = mStackObject->GetSelector()->GetTreeTab();
    if (!table)
        return;
    int count = table->CountEntries();
    bool visitor = mPerson->GetPersonData(0xd) != 0; // Wii: IsVisitor
    s16 level = mPerson->GetPersonData(0x11);
    for (int i = count - 1; i >= 0; i--) {
        ITreeTableEntry *entry = (ITreeTableEntry *)table->GetNthOrderedEntry(i);
        if (mPerson == mStackObject && !entry->GetAllowOnSelf())
            continue;
        int available = 0;
        switch (mPerson->GetSimType()) {
        case 0:
            available = entry->GetAvailableToAdults();
            break;
        case 1:
            available = entry->GetAvailableToChimps();
            break;
        case 2:
            available = entry->GetAvailableToCats();
            break;
        case 3:
            available = entry->GetAvailableToLargeDogs();
            break;
        case 4:
            available = entry->GetAvailableToSmallDogs();
            break;
        case 5:
            available = entry->GetAvailableToBoars();
            break;
        }
        if (visitor && !entry->GetAvailableToVisitors())
            continue;
        if (!available)
            continue;
        if (entry->GetDebugOnly())
            continue;
        if (level < entry->GetAutonomyThreshold())
            continue;
        list.push_back(mPerson, mStackObject, entry->GetIndex(), 0);
    }
    if (mStackObject->GetType() == 2) {
        cXPerson *other = mStackObject->GetPerson();
        ITreeTableEntry *entry = (ITreeTableEntry *)other->GetCurrentAction()->GetEntry();
        if (entry && entry->GetCanJoin() && !entry->GetDebugOnly() && level >= entry->GetAutonomyThreshold())
            list.push_back(mPerson, other);
    }
}
