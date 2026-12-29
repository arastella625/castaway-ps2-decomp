#define INTERACTION_DECLARE_ONLY
#include "game/simulator/core2/ObjTestSim.h"

#include "common/EGlobal.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/InfluenceMap.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/ITreeTableEntry.h"
#include "game/simulator/core2/cXPerson.h"

// Adds what the object offers to an action menu, up to a number of items.
void ObjTestSim::AppendInteractionsForMenu(InteractionList &menu, int count, bool nearOnly)
{
    if (mStackObject->IsMultiTile() && mStackObject->mDef[8] > 0)
        return;
    TreeTab *table = mStackObject->GetSelector()->GetTreeTab();
    if (!table)
        return;
    int refused = 0;
    s16 prefixTree = table->GetPrefixCheckTreeID();
    if (prefixTree && mStackObject && mPerson)
        refused = !mPerson->RunCheckTree(mStackObject->mSelector->mBehavior, mStackObject->mID, prefixTree, 0);
    sMenuBuilder = this;
    sMenu = &menu;
    // An action that others can join is offered as such.
    ITreeTableEntry *current = (ITreeTableEntry *)mPerson->GetCurrentAction()->GetEntry();
    if (current && current->GetCanJoin()) {
        cXPerson *other = mStackObject->GetPerson();
        if (other && other != mPerson) {
            Interaction join(other, mPerson);
            count -= RunMenuCheckTree(menu, join);
        }
    }
    int checkArea = 0;
    if (_globals.mPlayerPerson == mPerson
        && InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, 0) && nearOnly)
        checkArea = 1;
    int entries = table->CountEntries();
    for (int i = 0; i < entries && count > 0; i++) {
        ITreeTableEntry *entry = (ITreeTableEntry *)table->GetNthOrderedEntry(i);
        if (refused && !entry->GetIgnorePrefixTree())
            continue;
        if (entry->GetDebugOnly())
            continue;
        if (checkArea) {
            FTileRect area;
            GetFixedWorld()->mInfluenceMap->CalculateAffectedArea(mStackObject, entry, area);
            if (!area.ContainsPt(mPerson->GetLocationRef()))
                continue;
        }
        Interaction action(mPerson, mStackObject, entry->GetIndex(), 0x32);
        action.SetDebugOverride(entry->GetDebugOnly());
        count -= RunMenuCheckTree(menu, action);
    }
    sMenuBuilder = 0;
}
