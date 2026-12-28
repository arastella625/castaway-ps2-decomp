#include "common/EGlobal.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/InteractionList.h"
#include "game/ISimInstance.h"

// The game layer's helpers for placed objects (game/unity on Wii).

class cXPerson;
void CollectInteractionsForObject(cXObject *object, InteractionList &list, cXPerson *person, int a,
                                  bool b); // 0x32B770

void OrientObjectInstance(cXObject *object)
{
    if (object->GetISimInstance())
        ((ISimInstance *)object->GetISimInstance())->BaseSimInstance()->ApplyFlags();
}

IBaseSimInstance *GetObjectInstance(cXObject *object)
{
    return object ? object->GetISimInstance() : 0;
}

void CollectInteractionsForObject(cXObject *object, InteractionList &list, int a)
{
    if (object) {
        cXPerson *person = _globals.mPlayerPerson;
        if (person)
            CollectInteractionsForObject(object, list, person, a, false);
    }
}

const u16 *GetObjectMenuName(cXObject *object)
{
    ObjSelector *selector = object->GetSelector();
    if (selector->GetIsPerson())
        return selector->GetUserName().c_str();
    return object->GetObjectCatalogShortName();
}

ObjSelector *ISimInstance::GetSelector()
{
    if (mObject)
        return mObject->GetSelector();
    return 0;
}
