#include "game/simulator/core2/ObjTestSim.h"

#include "common/eastl.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/TTabScratchEntry.h"
#include "game/simulator/core2/cXPerson.h"

// Whether a Sim may do an interaction: by the kind of Sim, then by the object's check trees. The
// answer goes in the interaction's flags. A caller that passes an entry gets the tree table entry
// with whatever the check tree changed in its ads.
void ObjTestSim::TestInteraction(Interaction *action, bool automatic, bool prefix, bool check, TTabScratchEntry **scratch)
{
    action->SetAvailable(false);
    action->SetChecked(true);
    cXObject *object = action->GetStackObjectOutOfLine();
    ITreeTableEntry *entry = (ITreeTableEntry *)action->GetEntry();
    if (!entry)
        return;
    if (prefix && entry->GetIgnorePrefixTree())
        prefix = false;
    s16 params[4];
    memset(params, 0, sizeof(params));
    if (automatic)
        params[0] = 1;
    if (action->IsJoin())
        params[1] = 1;
    cXPerson *person = (cXPerson *)action->GetPerson();
    person->SetData(0x32, 0);
    int available = 1;
    if (object->IsBurning())
        available = 0;
    else if (automatic && object->GetData(0x19) > 0)
        available = 0;
    switch (person->GetSimType()) {
    case 0:
        if (!entry->GetAvailableToAdults())
            available = 0;
        break;
    case 2:
        if (!entry->GetAvailableToCats())
            available = 0;
        break;
    case 3:
        if (!entry->GetAvailableToLargeDogs())
            available = 0;
        break;
    case 4:
        if (!entry->GetAvailableToSmallDogs())
            available = 0;
        break;
    case 1:
        if (!entry->GetAvailableToChimps())
            available = 0;
        break;
    case 5:
        if (!entry->GetAvailableToBoars())
            available = 0;
        break;
    default:
        available = 0;
        break;
    }
    if (available) {
        if (scratch) {
            *scratch = (TTabScratchEntry *)sCheckTreeModEntry;
            (*scratch)->CopyFrom(entry);
        }
        s16 checkTree;
        if (!check) {
            checkTree = 0;
        } else {
            checkTree = entry->GetCheckTreeID();
            if (!checkTree)
                check = false;
        }
        if (checkTree || prefix) {
            if (!mTempObject) {
                mTempObject = person;
                for (int i = 0; i < 8; i++)
                    mSavedTemps[i] = person->GetTemp(i);
            }
            if (prefix) {
                s16 prefixTree = object->GetSelector()->GetTreeTab()->GetPrefixCheckTreeID();
                if (prefixTree)
                    available = person->RunCheckTree(object->mSelector->mBehavior, object->mID, prefixTree, params);
            }
            if (available && checkTree && check)
                available = person->RunCheckTree(object->mSelector->mBehavior, object->mID, checkTree, params);
            if (action->GetDebugOverride()) {
                available = 1;
                person->GetData(0x32);
                person->SetData(0x32, 0);
            }
        } else {
            available = 1;
        }
        // Something in another room costs no motive 13.
        if (scratch && object->GetRoom() != person->GetRoom())
            (*scratch)->GetAd(13).SetMax(0);
    }
    action->SetAvailable(available);
    if (check)
        SetupInteractionColors(action, person->GetData(0x32));
}
