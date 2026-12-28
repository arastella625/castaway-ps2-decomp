#define CTILEPT_DECLARE_ONLY
#include "game/interactor/ObjectManipulator.h"

#include "common/EGlobal.h"
#include "game/ISimInstance.h"
#include "game/interactor/CreateObject.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// The object a build tool carries, and the grid object that shows where it would stand.

inline void InteractorModule::PlacementObject::DestroyGridObject(cXMTObject *&object)
{
    BluePrintGrid::SetObjectInHand(0);
    if (object) {
        GetObjectModule()->KillObject(object->mID);
        object = 0;
    }
}

int InteractorModule::PlacementObject::SetObjectColor(cXObject *object, u8 color)
{
    if (!object)
        return 0;
    IBaseSimInstance *instance = object->GetISimInstance();
    if (instance)
        instance->SetColorIndex(color);
    object->SetColorIndex(color);
    cXMTObject *part = object->GetMTObject();
    if (!part)
        return 1;
    for (part = part->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
        part->SetColorIndex(color);
        instance = part->GetISimInstance();
        if (instance)
            instance->SetColorIndex(color);
    }
    return 1;
}

int InteractorModule::PlacementObject::Drop(PlacementData *data)
{
    if (mObject && FinalUserPlaceObject(mObject, data) == 1) {
        mObject = 0;
        DestroyGridObject(mGridObject);
        ClearDrawOverride();
        return 1;
    }
    UISimulatorSupport::play_sound(0x6E2778B7);
    return 0;
}

int InteractorModule::PlacementObject::Destroy()
{
    int destroyed = 0;
    if (mObject) {
        Globs::s_handlingPlacementObject = 1;
        destroyed = DestroyObject(mObject);
        Globs::s_handlingPlacementObject = 0;
        mObject = 0;
        ClearDrawOverride();
    }
    if (mGridObject)
        DestroyGridObject(mGridObject);
    return destroyed;
}

int InteractorModule::PlacementObject::InitializeGridObject(cXMTObject *object)
{
    int initialized;
    if (object) {
        object->Initialize();
        Globs::pEORGlobals->AllocInstance(object);
        initialized = 1;
    } else {
        initialized = 0;
    }
    return initialized;
}

void InteractorModule::PlacementObject::AssignOffsetsToGridObject(cXMTObject *grid, cXObject *object)
{
    if (grid && object && object->IsMultiTile()) {
        cXMTObject *part = object->GetMTObject();
        part->AssignOffsets();
        for (cXMTObject *copy = grid; copy; copy = copy->GetNextMultiTileObject()) {
            if (part) {
                copy->mPartOffset[0] = part->mPartOffset[0];
                copy->mPartOffset[1] = part->mPartOffset[1];
                copy->mPartOffset[2] = part->mPartOffset[2];
                part = part->GetNextMultiTileObject();
            }
        }
    }
}

// IsLegalToPlaceAtLocation contains it.
inline void InteractorModule::PlacementObject::PickupInline()
{
    if (mObject && mObject->IsInWorldOutOfLine()) {
        Globs::s_handlingPlacementObject = 1;
        mObject->Pickup();
        Globs::s_handlingPlacementObject = 0;
    }
    if (mGridObject && mGridObject->IsInWorldOutOfLine())
        mGridObject->Pickup();
}

void InteractorModule::PlacementObject::Pickup()
{
    PickupInline();
}

int InteractorModule::PlacementObject::IsLegalToPlaceAtLocation(FTilePt &tile, PlacementData &data)
{
    if (!mObject)
        return 0;
    PickupInline();
    cXObject *object = mObject;
    if (!object)
        return 0;
    if (object->IsInWorldOutOfLine())
        return 0;
    int legal;
    if (object->IsMultiTile())
        legal = IsLegalToPlaceMultiTileAtLocation(object, tile);
    else
        legal = IsLegalToPlaceSingleTileAtLocation(object, tile, data);
    return legal;
}

int InteractorModule::PlacementObject::CanObjectBeDestroyed()
{
    if (mObject)
        return InteractorModule::CanObjectBeDestroyed(mObject);
    return 0;
}

void InteractorModule::PlacementObject::ResetDirection()
{
    if (mObject) {
        Globs::s_handlingPlacementObject = 1;
        InteractorModule::SetDirection(mStartDirection, mObject);
        Globs::s_handlingPlacementObject = 0;
    }
}

void InteractorModule::PlacementObject::SetDirection(int direction)
{
    if (mObject) {
        Globs::s_handlingPlacementObject = 1;
        InteractorModule::SetDirection(direction, mObject);
        Globs::s_handlingPlacementObject = 0;
    }
}

// No new object while something burns.
int InteractorModule::PlacementObject::CreateNewPlacementObjectFromGuid(u32 guid, u8 color)
{
    if (mObject || UISimulatorSupport::FireMarshall::GetCompositeFireValue(true) > 1.0f)
        return 0;
    mObject = CreateObjectFromGUIDInline(guid);
    if (mObject) {
        SetObjectColor(mObject, color);
        CreateGridObject(mObject->GetLocationRef(), mObject);
        mDrawTile = mObject->GetLocationRef();
    }
    return mObject != 0;
}

cXMTObject *InteractorModule::PlacementObject::CreateGridTile(ObjSelector *selector)
{
    ObjectModule *module = GetObjectModule();
    cXMTObject *object = new cXMTObject(selector, mGridObject, module);
    module->AddObject(object, 0, 0);
    InitializeGridObject(object);
    return object;
}

// A part of a larger object grabs the whole of it.
int InteractorModule::PlacementObject::GrabExistingObjectInstanceFromId(s16 id)
{
    cXObject *object = GetObjectModule()->GetObjectFromID(id);
    if (object) {
        object = GetLeadObjectImpl(object);
        if (object) {
            if (object->UserCanPickup()) {
                mObject = object;
                mStartTile = object->GetLocationRef();
                mDrawTile = mStartTile;
                mStartDirection = mObject->GetData(1);
                CreateGridObject(mStartTile, object);
                UpdateAllObjectsInWorldInline(mObject);
                return 1;
            }
            object->UserCanPickup();
        }
    }
    return 0;
}

// The grid object decides whether the place is free; then both go there.
void InteractorModule::PlacementObject::Place(const FTilePt &tile, PlacementData &data)
{
    if (mObject && mGridObject->CanPlace(tile, 1, 0, 0)) {
        Globs::s_handlingPlacementObject = 1;
        if (data.mInSlot)
            mObject->Place(tile, 1, mObject->GetObjectFromID(data.mObjectID), data.mSlot);
        else
            mObject->Place(tile, 1, 0, 0);
        Globs::s_handlingPlacementObject = 0;
        if (mGridObject)
            mGridObject->Place(tile, 1, 0, 0);
    }
}

// Shades the object, and marks each part of the grid object with highlight 2 where it may stand
// and 4 where it may not. A part on a buildable tile is marked as free either way.
void InteractorModule::PlacementObject::SetShaderToValidState(bool valid)
{
    if (mObject) {
        ShadeModelToShowValidState(mObject, valid);
        if (mObject->IsMultiTile()) {
            cFixedWorld *world = GetFixedWorld();
            FTilePt location = mObject->GetLocationRef();
            for (cXMTObject *part = mGridObject->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
                bool free = valid;
                if (!valid) {
                    FTilePt tile = location;
                    tile += FTilePt(part->mPartOffset[0], part->mPartOffset[1]);
                    if (!world->OutOfBounds(CTilePt(tile, 0)) && world->IsBuildable(CTilePt(tile, 0)))
                        free = true;
                }
                ISimInstance *instance = (ISimInstance *)part->GetISimInstance();
                instance->SetHighlight(2, free);
                instance->SetHighlight(4, !free);
            }
        } else {
            for (cXMTObject *part = mGridObject->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
                ISimInstance *instance = (ISimInstance *)part->GetISimInstance();
                instance->SetHighlight(2, valid);
                instance->SetHighlight(4, !valid);
            }
        }
    }
}
