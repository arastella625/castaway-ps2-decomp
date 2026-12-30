#include "game/simulator/core2/cXPerson.h"

typedef eastl::vector<ObjectRecord, eastl::allocator> ObjectRecords;

inline ObjectRecord *ObjectRecords::erase(ObjectRecord *position)
{
    return eastl::erase_by_copy(*this, position);
}

// Drops the last object's record when its tree is done, and gives its icon to the others that set
// one. With no object left, or a sub-action done, the action is complete.
void cXPerson::StackJustPopped()
{
    bool erased = false;
    s16 depth = GetStackSize();
    if (mObjectRecords.size() == 0)
        return;
    ObjectRecord *last = mObjectRecords.end() - 1;
    if (depth == last->mStackSize - 1) {
        last->mObject->SetData(0x3e, last->mObject->GetData(0x3e) - 1);
        for (ObjectRecord *it = mObjectRecords.begin(); it != mObjectRecords.end(); ++it) {
            if (it->mSetIcon && field_0x538)
                mActionQueue.SetIconObject(it->mObject, 0);
        }
        mObjectRecords.erase(last);
        erased = true;
    } else if (depth < last->mStackSize) {
        last->mObject->SetData(0x3e, last->mObject->GetData(0x3e) - 1);
        mObjectRecords.erase(last);
        erased = true;
    }
    if (mObjectRecords.size() == 0) {
        CompleteCurrentAction();
    } else if (erased) {
        if (mActionQueue.Count() != 0 && mActionQueue.At(0)->GetRunAsSub())
            CompleteCurrentAction();
    }
}
