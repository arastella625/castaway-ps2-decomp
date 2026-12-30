// Placing an object: the functions of InteractorUtils.cpp's kind that call CTilePt's copies.
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/InteractorManager.h"
#include "game/interactor/CreateObject.h"
#include "game/interactor/ObjectManipulator.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/cXObject.h"

// Whether the object can stand on the tile, or, when something already does, in one of its slots;
// `data` gets the slot. On an object of several tiles it turns to the first side that is free.
int InteractorModule::IsLegalToPlaceSingleTileAtLocation(cXObject *object, FTilePt &tile, PlacementData &data)
{
    PlacementData *out = &data;
    int level;
    if (CoreIsLegalToPlace(object, tile, level))
        return 1;
    if (gPlacementError != 0xb || object->IsMultiTile())
        return 0;
    int error = gPlacementError;
    s16 heights = object->GetData(4);
    CTilePt where(tile, level);
    for (ObjectIterator it(where, ObjectIterator::kAll); !it.finished(); ++it) {
        int count = (*it)->CountObjectSlots();
        for (int i = 0; i < count; i++) {
            ObjectSlot *slot = (*it)->GetObjectSlotOutOfLine(i);
            if (slot) {
                s16 mask = ObjectSlot::GetHeightMask(slot->mHeight);
                if ((s16)(heights & mask) && object->UserCanPlace(tile, level, *it, i)) {
                    if (out) {
                        out->mObjectID = (*it)->mID;
                        out->mSlot = i;
                        out->mInSlot = 1;
                    }
                    int direction = (*it)->GetData(1);
                    if ((*it)->IsMultiTile()) {
                        int side;
                        for (side = 0; side < 4; side++) {
                            FTilePt beside = (*it)->GetLocationRef();
                            beside += FTilePt(direction & 7);
                            if (!object->GetObstacleAtLocation(beside, level, false))
                                break;
                            direction += 2;
                        }
                        if (side == 4)
                            direction = object->GetData(1);
                    }
                    int turn = direction - object->GetData(1);
                    if (out && out->field_0x8)
                        object->Turn(turn / object->GetData(0x17));
                    return 1;
                }
            }
        }
    }
    gPlacementError = error;
    if (heights && !(heights & ~ObjectSlot::GetHeightMask(4)))
        gPlacementError = 0x24;
    return 0;
}

// Wii's name. BUG: the last row and column count as outside.
static inline int IsObjectInRange(cXObject *object)
{
    int inRange = 0;
    CTilePt tile = object->GetCTilePt();
    if (tile.GetXOutOfLine() >= 0 && tile.GetXOutOfLine() <= GetFixedWorld()->GetXSize() - 1 && tile.GetYOutOfLine() >= 0 &&
        tile.GetYOutOfLine() <= GetFixedWorld()->GetYSize() - 1)
        inRange = 1;
    return inRange;
}

// Wii's name.
static inline int IsLegalToPlaceAtLocation(cXObject *object, FTilePt &tile, InteractorModule::PlacementData *data)
{
    if (object && !object->IsInWorldOutOfLine()) {
        if (object->IsMultiTile())
            return InteractorModule::IsLegalToPlaceMultiTileAtLocation(object, tile);
        return InteractorModule::IsLegalToPlaceSingleTileAtLocation(object, tile, *data);
    }
    return 0;
}

// Puts the object down for good on the tile it is on, or in the slot `data` names.
int InteractorModule::FinalUserPlaceObject(cXObject *object, PlacementData *data)
{
    if (!object)
        return 0;
    FTilePt location = object->GetLocationRef();
    int inRange = IsObjectInRange(object);
    if (object->IsInWorldOutOfLine()) {
        Globs::s_handlingPlacementObject = 1;
        object->Pickup();
        Globs::s_handlingPlacementObject = 0;
    }
    FTilePt tile = location;
    tile.CenterOnTile();
    PlacementData where;
    PlacementData *place = &where;
    if (data)
        *place = *data;
    if (IsLegalToPlaceAtLocation(object, tile, place) && inRange) {
        if (!place->mInSlot)
            object->UserPlace(tile, 1, 0, 0);
        else
            object->UserPlace(tile, 1, object->mModule->GetObjectFromID(place->mObjectID), place->mSlot);
        ShadeModelToShowValidState(object, true);
        UpdateAllObjectsInWorldAfterFirstPickupOrFinalPlace(object);
        return 1;
    }
    return 0;
}
