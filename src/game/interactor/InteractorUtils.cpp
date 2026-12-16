#include "game/interactor/InteractorManager.h"


#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/objectdata/XObjLang.h"

// What the build tools do to the world: free functions of the namespace.

// An object goes when the tool that asks is the grab tool, or when nothing stops it.
int InteractorModule::DestroyObject(cXObject *object)
{
    bool grabbing = false;
    InteractorManager *manager = InteractorManager::GetSingletonInline();
    if (manager->field_0x0)
        grabbing = manager->GetPlayerInteractorInline(0, 7) != 0;
    if (InteractorModule::CanObjectBeDestroyed(object) || grabbing) {
        GetObjectModule()->KillObject(object->mID);
        GetHouse()->ComputeAndStoreLotData();
        GetObjectFolder()->FreeUnusedData();
        return 1;
    }
    return 0;
}

// Bit 3 of the object's data 0x2B allows it, unless something stands in its first slot (in any
// part's, for an object of several tiles).
int InteractorModule::CanObjectBeDestroyed(cXObject *object)
{
    bool allowed = ((u16)object->GetData(0x2b) >> 3) & 1;
    if (allowed) {
        if (!object->IsMultiTile()) {
            if (object->GetContainedObject(0))
                allowed = false;
        } else {
            cXMTObject *part = object->GetMTObject();
            if (!part->IsDynamic()) {
                for (part = part->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
                    if (part->GetContainedObject(0)) {
                        allowed = false;
                        break;
                    }
                }
            }
        }
    }
    return allowed;
}

// Within a tile of the lot's edge counts as outside.
// BUG: x is tested against the lot's height and y against its width.
int InteractorModule::IsPosOutsideWorld(const EVec3 &pos)
{
    f32 height = GetFixedWorld()->GetYSize() - 1.0f;
    f32 width = GetFixedWorld()->GetXSize() - 1.0f;
    if (pos.x < 1.0f || pos.x > height)
        return 1;
    if (pos.y < 1.0f || pos.y > width)
        return 1;
    return 0;
}

cXObject *InteractorModule::CreateObjectFromGUID(u32 guid)
{
    ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(guid);
    if (selector) {
        s16 id = GetObjectModule()->MakeNewOutOfWorldObject(selector->GetMasterSelector(), 0);
        return GetObjectModule()->GetObjectFromID(id);
    }
    return 0;
}

// Turns the object to face `direction`, an eighth at a time, and puts it back on its tile.
int InteractorModule::SetDirection(int direction, cXObject *object)
{
    if (object && object->GetData(1) != direction) {
        FTilePt tile = object->GetLocationRef();
        if (object->IsInWorldOutOfLine())
            object->Pickup();
        for (int i = 0; i < 8 && object->GetData(1) != direction; i++)
            object->Turn(1);
        if (object->CanPlace(tile, object->GetLevelOutOfLine(), 0, 0))
            object->Place(tile, object->GetLevelOutOfLine(), 0, 0);
    }
}

void InteractorModule::UpdateAllObjectsInWorldAfterFirstPickupOrFinalPlace(cXObject *object)
{
    GetFixedWorld()->ComputeRooms(0);
    EHouse *house = _globals.mHouse;
    if (house->mObjectMan)
        house->mObjectMan->ReOrientHouse(false);
    if (object->GetPortal() || object->GetData(0x10) == 1 || _globals.CheckForZeroExtentOverride(object))
        house->ReCalcHouse();
}

// A tile cut by a diagonal wall has the room on its first side.
int InteractorModule::GetRoomIdFromPoint(const CTilePt &tile)
{
    cFixedWorld *world = GetFixedWorld();
    u16 id = world->GetRoom(tile);
    RoomManager *manager = GetRoomManager();
    if (!manager)
        return 0;
    if (id == 0xfffb) {
        Room *first;
        Room *second;
        int firstSides;
        int secondSides;
        manager->ResolveDiagonal(tile, &first, &second, &firstSides, &secondSides);
        TileWalls walls = world->GetWall(tile);
        if (walls.HasWall(0x20))
            id = first->mID;
        else {
            walls.HasWall(0x10);
            id = first->mID;
        }
    }
    return id;
}

// Every part's instance, once each; a dynamic object has one for all its parts.
void InteractorModule::GetObjectInstancesList(cXObject *object, TNodeList<IBaseSimInstance *> &instances)
{
    instances.RemoveAll();
    if (object) {
        if (object->IsMultiTile()) {
            cXMTObject *part = object->GetMTObject();
            if (part->IsDynamic()) {
                IBaseSimInstance *instance = object->GetISimInstance();
                if (instance)
                    instances.AddTail(instance);
            } else {
                for (part = part->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
                    IBaseSimInstance *instance = part->GetISimInstance();
                    NLIteratorPtrType *found = instances.Search(instance);
                    if (instance && !found)
                        instances.AddTail(instance);
                }
            }
        } else {
            IBaseSimInstance *instance = object->GetISimInstance();
            if (instance)
                instances.AddTail(instance);
        }
    }
}
