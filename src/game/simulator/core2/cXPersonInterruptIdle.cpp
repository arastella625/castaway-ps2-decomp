#include "game/simulator/core2/cXPerson.h"

#include "game/simulator/core2/ObjTestSim.h"

#define OBJECT_ERROR_CHECK(condition, code) TREE_CHECK(this, condition, code, return -1)

// Wii's name and spelling. An idle that something waits behind: the first queued action is
// tested again and, if it still can run, pushed on the stack. 1 leaves the idle by its true
// branch, 2 stays in it (the action is gone from the queue) and 3 means a tree was pushed.
long cXPerson::executeInterruptOnIdlePrimitve(StackElem *elem, s16 *counter, bool allow)
{
    SetData(8, GetData(8) | 0x40);
    if (mActionQueue.Count() == 0)
        return 1;
    if (elem->mWaiting == 1 && !mActionQueue.At(0)->GetContinuation())
        return 1;
    Interaction *action = mActionQueue.At(0);
    if (!action->GetRunAsSub()) {
        if (!allow)
            return 1;
        OBJECT_ERROR_CHECK(!field_0x538, 0x51);
    }
    cXObject *object = action->GetStackObjectOutOfLine();
    if (!object) {
        mActionQueue.Remove(0);
        return 2;
    }
    int visible = mActionQueue.IsVisibleInline(*action);
    ObjTestSim test(this, object);
    test.TestInteraction(action, false, true, true, 0);
    if (!action->GetAvailable()) {
        ActionSkipped(*action);
        return 2;
    }
    s16 tree = action->field_0x38;
    if (tree == 0) {
        ActionSkipped(*action);
        return 2;
    }
    if (!GosubObjectTree(object, action->field_0x18, tree, 0)) {
        ActionSkipped(*action);
        return 2;
    }
    if (!action->GetContinuation() && !visible) {
        if (visible != mActionQueue.IsVisibleInline(*action))
            mActionQueue.UpdateAction(0);
    }
    field_0x538 = 1;
    UpdateCurrentAction();
    *counter = 0;
    elem->mWaiting = 1;
    GetCurElem()->mStackObject = object->GetID();
    SetData(8, GetData(8) | 0x40);
    return 3;
}
