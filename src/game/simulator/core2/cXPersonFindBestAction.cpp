#define INTERACTIONLIST_INLINE
#include "game/simulator/core2/InteractionList.h"
#include "game/simulator/core/Motives.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/ObjTestSim.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core2/cXPerson.h"

extern "C" int rand();

extern int checkTreeCount; // 0x49234C  Wii's name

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
