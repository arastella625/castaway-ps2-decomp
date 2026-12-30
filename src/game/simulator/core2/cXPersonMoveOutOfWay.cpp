#include "game/simulator/core2/cXPerson.h"

#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/objectdata/XObjLang.h"

int IsAskedToMove(cXPerson *person); // 0x1ABF80

// Sends the Sim a few tiles away: an object made for it (0x7C4) goes where the Sim is, with a
// routing slot of one to five tiles around it, and the Sim gets the action to walk to that slot.
// Bit 0 of person data 0x17 says that it was asked.
int cXPerson::MoveOutOfWay(int priority)
{
    if (IsAskedToMove(this))
        return 0;
    ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(0x7c4);
    if (!selector)
        return 0;
    s16 id = mModule->MakeNewOutOfWorldObject(selector, 0);
    if (!id)
        return 0;
    cXObject *object = mModule->GetObjectFromID(id);
    if (!object->CanPlace(GetLocationRef(), mLevel, 0, 0))
        return 0;
    object->Place(GetLocationRef(), mLevel, 0, 0);
    RoutingSlot slot;
    slot.AllowDirection(0);
    slot.AllowDirection(2);
    slot.AllowDirection(4);
    slot.AllowDirection(6);
    slot.mFlags |= 0x100; // Wii: AllowAnyRotation
    slot.SetDistances(0x10, 0x50, 0x10);
    slot.mFacing = -3; // Wii: AllowAnyFacing
    slot.mMultiplier[0] = 1;
    slot.mFlags |= 0x2000; // Wii: SetHasRandomScoring
    object->mRoutingSlots[0] = slot;
    InteractionStorage storage;
    Interaction *action = (Interaction *)&storage;
    action->ConstructOutOfLine(this, object, 3, priority);
    if (!AddAction(action)) {
        mModule->KillObject(id);
        action->DestroyOutOfLine(2);
        return 0;
    }
    SetPersonData(0x17, GetPersonData(0x17) | 1);
    action->DestroyOutOfLine(2);
    return 1;
}
