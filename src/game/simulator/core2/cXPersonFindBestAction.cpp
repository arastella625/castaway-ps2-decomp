#define INTERACTIONLIST_INLINE
#include "game/simulator/core2/InteractionList.h"
#include "game/simulator/core/Motives.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/ITreeTableEntry.h"
#include "game/simulator/core2/ObjTestSim.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core2/cXPerson.h"

extern "C" int rand();

extern int checkTreeCount; // 0x49234C  Wii's name

// Wii's name. Scores what the Sim could do with one object and adds each to the list: how far the score that
// Motives works out is above the Sim's own, less with distance, and a fifth more when the object is the Sim's.
// An entry with dynamic ads runs its check tree, which fills them in; the table's prefix check tree runs once,
// before the first of those that doesn't ignore it, and turns down the rest of those when it fails.
void cXPerson::ScoreInteractions(cXObject *object, InteractionList &list, ScoredList &scored, ObjTestSim &sim, f32 score)
{
    int relationship = 0;
    if (object->GetPerson())
        relationship = mNeighbor->GetMiscRelFlags(object->GetPerson()->GetNeighborID());
    bool owned = object->IsOwnedBy(mNeighbor);
    int prefixState = 0;
    f32 distance = CalcShortDistance(object);
    s16 prefix = 0;
    if (object->mSelector->GetTreeTab())
        prefix = object->mSelector->GetTreeTab()->GetPrefixCheckTreeID();
    ScoredInteraction result;
    for (InteractionList::iterator i = list.begin(); (Interaction *)i != (Interaction *)list.end(); i.Advance()) {
        result.mFlags.clearFlag(2);
        switch (prefixState) {
        case 0:
            result.mFlags.clearFlag(3);
            break;
        case 1:
            result.mFlags.setFlag(3);
            break;
        case 2:
            if (!((ITreeTableEntry *)((Interaction *)i)->GetEntry())->GetIgnorePrefixTree())
                continue;
            break;
        }
        ITreeTableEntry *entry;
        int dynamic = ((ITreeTableEntry *)((Interaction *)i)->GetEntry())->GetAllowDynamicAds();
        if (dynamic) {
            if (prefix && prefixState == 0 && !((ITreeTableEntry *)((Interaction *)i)->GetEntry())->GetIgnorePrefixTree()) {
                checkTreeCount++;
                if (RunCheckTree(object->mSelector->mBehavior, object->GetID(), prefix, 0)) {
                    prefixState = 1;
                    result.mFlags.setFlag(3);
                } else {
                    prefixState = 2;
                    continue;
                }
            }
            TTabScratchEntry *ads = (TTabScratchEntry *)ObjTestSim::sCheckTreeModEntry;
            sbAllowingCheckTreeAds = 1;
            sim.TestInteraction(i, true, false, true, &ads);
            sbAllowingCheckTreeAds = 0;
            if (((Interaction *)i)->GetAvailable())
                result.mFlags.setFlag(2);
        } else
            sim.TestInteraction(i, true, false, false, 0);
        if (!((Interaction *)i)->GetAvailable())
            continue;
        if (dynamic)
            entry = (ITreeTableEntry *)ObjTestSim::sCheckTreeModEntry;
        else
            entry = (ITreeTableEntry *)((Interaction *)i)->GetEntry();
        f32 nearness = 1.0f / (distance * ((Interaction *)i)->field_0x2c + 1.0f);
        result.mScore = (((MotiveEffects *)mMotiveCurves)->GetInteractionScore(entry, object, relationship) - score) * nearness;
        if (owned)
            result.mScore *= 1.2f;
        result.mFlags.setFlag(1, ((Interaction *)i)->GetAutoFirstSelect());
        result.mGUID = ((u32 *)((Interaction *)i)->GetStackObjectOutOfLine()->GetDef())[7];
        result.mObjectID = ((Interaction *)i)->GetStackObjectOutOfLine()->GetID();
        result.mTreeTabIndex = entry->GetIndex();
        result.mBehavior = ((Interaction *)i)->GetStackObjectOutOfLine()->mSelector->mBehavior;
        result.mCheckTreeID = entry->GetCheckTreeID();
        result.mPrefixCheckTreeID = 0;
        result.mFlags.setFlag(0, ((Interaction *)i)->IsJoin());
        if (!entry->GetIgnorePrefixTree()) {
            if (!result.mFlags.testFlag(0))
                result.mPrefixCheckTreeID = prefix;
            else {
                TreeTab *table = ((Interaction *)i)->GetStackObjectOutOfLine()->mSelector->GetTreeTab();
                if (table)
                    result.mPrefixCheckTreeID = table->GetPrefixCheckTreeID();
            }
        }
        scored.push_back(result);
    }
}

// Primitive 3. Scores everything the Sim could do on its own with each object, or with those in
// one room, starting from a random one, then picks one. Leaves its object in the frame and its
// tree table entry in variable 0x14.
long cXPerson::TryFindBestAction(StackElem *elem, XPrimParam *param)
{
    checkTreeCount = 0;
    if (!elem->mWaiting || mScored.empty()) {
        bool full = false;
        long result = TestAutonomy(full);
        if (!full)
            return result;
        ObjTestSim sim(this);
        int count = mModule->GetNumObjectsOutOfLine();
        int start = rand() % count;
        s16 room = -1;
        const u8 *operand = (const u8 *)param;
        if (operand[1]) {
            s16 scope, data;
            GetShortComboValueOutOfLine(operand[0], &scope, &data);
            if (InterpValue(scope, data, 0, 0, &room, 0) == -1)
                return -1;
        }
        bool primary = IsPrimarySim(-1);
        f32 score = ((MotiveEffects *)mMotiveCurves)->GetCurrentScore();
        for (int i = 0; i < count; i++) {
            cXObject *object = mModule->GetObjectFromID((start + i) % count + 1);
            if (object && (room == -1 || object->GetRoom() == room)) {
                InteractionList list;
                GatherInteractions(object, list, sim, primary);
                if (list.size() == 0)
                    continue;
                ScoreInteractions(object, list, mScored, sim, score);
            }
        }
    }
    bool again = false;
    ScoredInteraction *chosen = SelectInteraction(mScored, again);
    if (again) {
        elem->mWaiting = 1;
        return 2;
    }
    if (chosen) {
        SetData(0x14, chosen->mTreeTabIndex);
        elem->mStackObject = chosen->mObjectID;
        mScored.clear();
        return 1;
    }
    mScored.clear();
    return 0;
}
