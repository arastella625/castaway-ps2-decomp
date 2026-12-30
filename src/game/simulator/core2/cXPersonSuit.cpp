#include "game/animation/SAnimator2.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core2/PropTableImpl.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/objectdata/XObjLang.h"

// Primitive 6. Wii's names for the class and its functions; the fields' are ours.
class ChangeSuitParam {
public:
    u8 mSuit;   // 0x00  the Sim's own suit, or an entry of the property table
    u8 mScope;  // 0x01  whose table: 0 the global one, 1 the Sim's own suits, 2 the object's
    u16 mFlags; // 0x02  bit 0 takes the property off, bit 1 only loads it

    bool GetUndress() const { return mFlags & 1; }
    bool GetPreloadOnly() const { return (mFlags >> 1) & 1; }
};

// Changes the Sim's own suit, or puts on, takes off or loads one property of table 0x130.
long cXPerson::TryChangeSuit(StackElem *elem, XPrimParam *primParam)
{
    ChangeSuitParam *param = (ChangeSuitParam *)primParam;
    u32 namespaceID;
    switch (param->mScope) {
    case 1:
        break;
    case 2:
        namespaceID = elem->mBehavior->GetNamespaceID();
        break;
    case 0:
        namespaceID = elem->mBehavior->GetGlobNamespaceID();
        break;
    default:
        TREE_ERROR(0x30);
        return -1;
    }
    if (param->mScope == 1) {
        if (param->GetPreloadOnly())
            return 1;
        if (GetServiceNPC())
            return 1;
        if (GetPersonData(2) != param->mSuit)
            SetPersonData(2, param->mSuit);
        return ((SAnimator2 *)mAnimator)->TryChangeSuit();
    }
    AUTOPTR<PropTable> table;
    table.CreateInstance();
    switch (param->mScope) {
    case 2:
        namespaceID = elem->mBehavior->GetNamespaceID();
        break;
    case 0:
        namespaceID = elem->mBehavior->GetGlobNamespaceID();
        break;
    default:
        TREE_ERROR(0x30);
        return -1;
    }
    table->Load(namespaceID, 0x130);
    PropRef *prop = table->GetEntry(param->mSuit);
    TREE_CHECK(this, prop != 0, 0x31, return -1);
    if (param->GetUndress()) {
        ((SAnimator2 *)mAnimator)->Undress(prop);
        return 1;
    }
    if (param->GetPreloadOnly()) {
        if (((SAnimator2 *)mAnimator)->PreloadDress(prop))
            return 1;
        return 0;
    }
    ((SAnimator2 *)mAnimator)->Dress(prop);
    return 1;
}
