#ifndef GAME_INTERACTOR_CREATEOBJECT_H
#define GAME_INTERACTOR_CREATEOBJECT_H

#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/objectdata/XObjLang.h"

namespace InteractorModule {

// CreateObjectFromGUID's body; CreateNewPlacementObjectFromGuid contains it too.
inline cXObject *CreateObjectFromGUIDInline(u32 guid)
{
    ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(guid);
    if (selector) {
        s16 id = GetObjectModule()->MakeNewOutOfWorldObject(selector->GetMasterSelector(), 0);
        return GetObjectModule()->GetObjectFromID(id);
    }
    return 0;
}

}

#endif
