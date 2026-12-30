#define CTILEPT_DECLARE_ONLY
#include "game/interactor/ObjectManipulator.h"

#include "common/EGlobal.h"
#include "game/ISimInstance.h"
#include "game/interactor/CreateObject.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/Commander.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ISimInstance.h"

// Wii: GetTreeID, IsDoor, IsGate and IsWindow. cXObject.cpp has the same four bodies.
inline int cXObject::GetTreeID(ObjEntryPoint entry)
{
    return mSelector->GetFnTable()->HasFunction(entry);
}

inline bool cXObject::IsDoor()
{
    bool door = false;
    if (GetTypeOutOfLine() == 8 && GetHeightOutOfLine() == 2 && (s16)GetTreeID(kObjEntryPortal) != 0)
        door = true;
    return door;
}

inline bool cXObject::IsGate()
{
    bool gate = false;
    if (GetTypeOutOfLine() == 8 && GetHeightOutOfLine() == 1 && (s16)GetTreeID(kObjEntryPortal) != 0)
        gate = true;
    return gate;
}

inline bool cXObject::IsWindow()
{
    bool window = false;
    if (GetTypeOutOfLine() == 8 && (s16)GetTreeID(kObjEntryPortal) == 0)
        window = true;
    return window;
}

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
    ISimInstance *instance = object->GetISimInstance();
    if (instance)
        instance->ModifyColor(color);
    object->SetColorIndex(color);
    cXMTObject *part = object->GetMTObject();
    if (!part)
        return 1;
    for (part = part->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
        part->SetColorIndex(color);
        instance = part->GetISimInstance();
        if (instance)
            instance->ModifyColor(color);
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

// Rotate contains it.
inline void InteractorModule::PlacementObject::AssignOffsetsInline(cXMTObject *grid, cXObject *object)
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

void InteractorModule::PlacementObject::AssignOffsetsToGridObject(cXMTObject *grid, cXObject *object)
{
    AssignOffsetsInline(grid, object);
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

inline int IsLegalToPlaceObject(cXObject *object, FTilePt &tile, InteractorModule::PlacementData &data)
{
    if (!object)
        return 0;
    if (object->IsInWorldOutOfLine())
        return 0;
    int legal;
    if (object->IsMultiTile())
        legal = InteractorModule::IsLegalToPlaceMultiTileAtLocation(object, tile);
    else
        legal = InteractorModule::IsLegalToPlaceSingleTileAtLocation(object, tile, data);
    return legal;
}

// Rotate and ResetLocation contain it.
inline int InteractorModule::PlacementObject::IsLegalInline(FTilePt &tile, PlacementData &data)
{
    if (!mObject)
        return 0;
    PickupInline();
    return IsLegalToPlaceObject(mObject, tile, data);
}

int InteractorModule::PlacementObject::IsLegalToPlaceAtLocation(FTilePt &tile, PlacementData &data)
{
    return IsLegalInline(tile, data);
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

// One grid tile for each part of the object, all highlighted by the overlay's flag.
void InteractorModule::PlacementObject::CreateGridObject(const FTilePt &tile, cXObject *object)
{
    BluePrintGrid::SetObjectInHand(object);
    ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(0x437);
    if (object && object->IsMultiTile()) {
        cXMTObject *first = object->GetMTObject()->GetFirstMultiTileObject();
        for (cXMTObject *part = first; part; part = part->GetNextMultiTileObject()) {
            cXMTObject *copy = CreateGridTile(selector);
            if (!mGridObject)
                mGridObject = copy;
        }
        if (first)
            first->UserPickup(false);
        if (mGridObject)
            mGridObject->Reset(true);
        AssignOffsetsToGridObject(mGridObject, first);
        if (mGridObject->CanPlace(tile, 1, 0, 0))
            mGridObject->Place(tile, 1, 0, 0);
    } else if (object && !object->IsMultiTile()) {
        mGridObject = CreateGridTile(selector);
        if (object)
            object->UserPickup(false);
        if (mGridObject)
            mGridObject->Reset(true);
        cXMTObject *grid = mGridObject;
        grid->mPartOffset[0] = grid->mPartOffset[1] = grid->mPartOffset[2] = 0;
        if (mGridObject->CanPlace(tile, 1, 0, 0))
            mGridObject->Place(tile, 1, 0, 0);
    }
    for (cXMTObject *part = mGridObject->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject())
        part->SetMiscFlag(0x80, true);
    GlobalDispatch(0x8a, mGridObject->mID);
}

// Puts the object back where it was. What sits in a wall runs its placement tree again.
void InteractorModule::PlacementObject::Reset()
{
    ResetDirection();
    ResetLocation();
    cXObject *object = mObject;
    if (object && (object->IsStructure() || object->IsDoor() || object->IsWindow() || object->IsGate())) {
        cXMTObject *lead = object->GetMTObject();
        if (lead) {
            for (cXMTObject *part = lead->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject())
                part->RunTree(kObjEntryUserPlacement, 0, 0);
        }
    }
    if (mGridObject)
        DestroyGridObject(mGridObject);
    mObject = 0;
    ClearDrawOverride();
}

// Turns the object by a quarter, and what stands on it with it.
void InteractorModule::PlacementObject::Rotate(int direction)
{
    if (mObject && mGridObject) {
        int facing = mObject->GetData(1);
        if (direction == 1) {
            facing -= 2;
            facing = facing < 0 ? 6 : (facing > 6 ? 0 : facing);
        } else if (direction == 0) {
            facing += 2;
            facing = facing < 0 ? 6 : (facing > 6 ? 0 : facing);
        }
        if (facing != mObject->GetData(1)) {
            FTilePt tile = mObject->GetLocationRef();
            Globs::s_handlingPlacementObject = 1;
            if (mObject->IsInWorldOutOfLine())
                mObject->Pickup();
            if (mGridObject->IsInWorldOutOfLine())
                mGridObject->Pickup();
            for (int i = 0; i < 8 && mObject->GetData(1) != facing; i++) {
                mObject->Turn(1);
                mGridObject->Turn(1);
                if (mObject->IsMultiTile()) {
                    cXObject *lead = GetLeadObjectImpl(mObject);
                    for (cXMTObject *part = lead->GetMTObject(); part; part = part->GetNextMultiTileObject()) {
                        for (int slot = part->CountObjectSlots() - 1; slot >= 0; slot--) {
                            cXObject *held = part->GetContainedObject(slot);
                            if (held && !held->IsMultiTile())
                                held->Turn(1);
                        }
                    }
                } else {
                    for (int slot = mObject->CountObjectSlots() - 1; slot >= 0; slot--) {
                        cXObject *held = mObject->GetContainedObject(slot);
                        if (held && !held->IsMultiTile())
                            held->Turn(1);
                    }
                }
            }
            PlacementData data;
            UISimulatorSupport::ObjectResData *res = UISimulatorSupport::GetResDataFromSelector(mObject->GetSelector());
            if (res && res->field_0x7)
                data.field_0x8 = 1;
            if (IsLegalInline(tile, data)) {
                if (data.mInSlot) {
                    mObject->Place(tile, 1, mObject->GetObjectFromID(data.mObjectID), data.mSlot);
                    mObject->ForceLocation();
                } else {
                    mObject->Place(tile, 1, 0, 0);
                    mObject->ForceLocation();
                }
            } else {
                Place(tile, data);
            }
            Globs::s_handlingPlacementObject = 0;
            if (mGridObject->CanPlace(tile, mGridObject->GetLevelOutOfLine(), 0, 0))
                mGridObject->Place(tile, mGridObject->GetLevelOutOfLine(), 0, 0);
            AssignOffsetsInline(mGridObject, mObject);
            OrientObjectInstance(mObject);
        }
    }
}

// Both ways put the object at its first tile; a legal place also wakes the parts and clears
// their highlights.
void InteractorModule::PlacementObject::ResetLocation()
{
    PlacementData data;
    int legal = IsLegalInline(mStartTile, data);
    PickupInline();
    if (legal) {
        if (mObject->IsMultiTile()) {
            cXMTObject *part = mObject->GetMTObject();
            for (part = part->GetFirstMultiTileObject(); part;
                 part = part->GetNextMultiTileObject()) {
                part->mModule->SetSimFlag(part->mID, (ObjectModule::SimFlag)1, true); // Wii: EnableSim
                part->SetHilite(part->mMiscFlags & 0x1e);
            }
        }
        if (data.mInSlot)
            mObject->Place(mStartTile, 1, mObject->GetObjectFromID(data.mObjectID), data.mSlot);
        else
            mObject->Place(mStartTile, 1, 0, 0);
        UpdateAllObjectsInWorldInline(mObject);
    } else {
        if (data.mInSlot)
            mObject->Place(mStartTile, 1, mObject->GetObjectFromID(data.mObjectID), data.mSlot);
        else
            mObject->Place(mStartTile, 1, 0, 0);
        UpdateAllObjectsInWorldInline(mObject);
    }
    ShadeModelToShowValidState(mObject, true);
}

int InteractorModule::PlacementObject::GetDrawOverrideFlag()
{
    return field_0x14;
}

cXObject *InteractorModule::PlacementObject::GetObjectInHand()
{
    return mObject;
}

InteractorModule::PlacementObject::~PlacementObject()
{
}

void InteractorModule::PlacementObject::Initialize()
{
    ClearDrawOverride();
}
