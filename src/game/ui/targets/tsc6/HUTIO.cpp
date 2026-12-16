#define CTILEPT_DECLARE_ONLY
#include "game/ui/targets/tsc6/HUTIO.h"
#include "game/EMemoryMeterWin.h"
#include "game/GameData.h"
#include "game/interactor/ObjectManipulator.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"

// The object memory meter doesn't look while the object goes.
void HUTIO::DeleteHutPlacementObject()
{
    if (mPlacementObject) {
        GetMemoryMeterWin(&_gd)->SkipPollMemoryLevels(true);
        GetObjectModule()->KillObject(mPlacementObject->GetID());
        mPlacementObject = 0;
        GetMemoryMeterWin(&_gd)->SkipPollMemoryLevels(false);
    }
}

// Makes a hut's object on a tile of level 1, turned by its rotation in the object's own steps
// (variable 0x17). In author mode it then runs its tree 0x1FC, as one placed by hand does.
// Only an object of several tiles is placed.
int HUTIO::AddObject(const CTilePt &tile, int rotation, int guid)
{
    InteractorModule::PlacementObject placement;
    cXObject *object = InteractorModule::CreateObjectFromGUID(guid);
    if (object->IsMultiTile()) {
        cXMTObject *first = object->GetMTObject()->GetFirstMultiTileObject();
        first->Turn(rotation / first->GetData(0x17));
        FTilePt place = tile.ToFTilePt();
        first->UserPlace(place, 1, 0, 0);
        first->SetWasPlacedByPlayer(true);
        if (_gd.IsAuthorMode()) {
            object = first->GetInteractionLeader();
            object->RunCheckTree(object->mSelector->mBehavior, object->GetID(), 0x1FC, 0);
        }
    }
    return 1;
}
