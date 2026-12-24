#include "game/simulator/core2/cXPerson.h"

// Wii: FollowSimsParam. GetAllowFailureTrees is its name; the fields' are ours.
class FollowSimsParam {
public:
    s16 mData; // 0x00
    s16 mType; // 0x02  0 mData is a parameter, 1 a slot, 2 a global slot
    u8 mFlags; // 0x04  bit 0 no failure trees

    bool GetAllowFailureTrees() const { return (mFlags & 1) ^ 1; }
};

// The slot to follow to. 2 when there is one, -1 with an error when there isn't.
long cXPerson::FollowGetRoutingSlot(StackElem *elem, XPrimParam *primParam, cXObject *object, RoutingSlot **slot)
{
    FollowSimsParam *param = (FollowSimsParam *)primParam;
    if (param->mType == 0) {
        TREE_CHECK(this, param->mData >= 0 || param->mData < elem->mNumParams, 8, return -1);
        int index = elem->GetParams()[param->mData];
        if (!(index >= 0 && index < object->GetNumRoutingSlots())) {
            TREE_CHECK(this, false, 0x25, return -1);
        }
        *slot = object->GetRoutingSlot(index);
    } else if (param->mType == 1) {
        int index = param->mData;
        if (!(index >= 0 && index < object->GetNumRoutingSlots())) {
            TREE_CHECK(this, false, 0x25, return -1);
        }
        *slot = object->GetRoutingSlot(index);
    } else {
        if (param->mType != 2) {
            TREE_CHECK(this, false, 0x25, return -1);
        }
        int index = param->mData;
        if (!(index >= 0 && index < mModule->GetNumGlobalRoutingSlots())) {
            TREE_CHECK(this, false, 0x25, return -1);
        }
        *slot = mModule->GetGlobalRoutingSlot(index);
    }
    (*slot)->SetAllowFailureTrees(param->GetAllowFailureTrees());
    return 2;
}
