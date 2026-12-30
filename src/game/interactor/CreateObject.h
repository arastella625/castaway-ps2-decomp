#ifndef GAME_INTERACTOR_CREATEOBJECT_H
#define GAME_INTERACTOR_CREATEOBJECT_H

#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/interactor/Interactor.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/objectdata/XObjLang.h"

// Wii's name. The instance takes the object's place and facing again.
void OrientObjectInstance(cXObject *object); // 0x34B038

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

// Wii: GetLeadObjectImpl: the first part of an object of several tiles.
inline cXObject *GetLeadObjectImpl(cXObject *object)
{
    if (object) {
        if (object->IsMultiTile()) {
            cXMTObject *lead = object->GetMTObject()->GetFirstMultiTileObject();
            return lead ? (cXObject *)lead : object;
        }
        return object;
    }
    return 0;
}

// Wii's name. Centres the tile and gives back the object's level.
inline int CoreIsLegalToPlace(cXObject *object, FTilePt &tile, int &level)
{
    if (object) {
        tile.CenterOnTile();
        level = object->GetLevelOutOfLine();
        if (object->CanPlace(tile, level, 0, 0) && object->UserCanPlace(tile, level, 0, 0))
            return 1;
    }
    return 0;
}

// The function's body; GrabExistingObjectInstanceFromId contains it too.
inline void UpdateAllObjectsInWorldInline(cXObject *object)
{
    GetFixedWorld()->ComputeRooms(0);
    EHouse *house = _globals.mHouse;
    if (house->mObjects)
        house->mObjects->ReOrientHouse(false);
    if (object->GetPortal() || object->GetData(0x10) == 1 || _globals.CheckForZeroExtentOverride(object))
        house->ReCalcHouse();
}

}

#endif
