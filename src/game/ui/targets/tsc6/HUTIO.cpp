#define CTILEPT_DECLARE_ONLY
#include "game/ui/targets/tsc6/HUTIO.h"
#include "game/EMemoryMeterWin.h"
#include "game/GameData.h"
#include "game/ISimInstance.h"
#include "game/interactor/ObjectManipulator.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/EHouse.h"
#include "common/EGlobal.h"
#include "game/interactor/Interactor.h"

// Wii's name. Turns a point of a hut that covers width by height tiles about the hut's middle.
inline int HUTIO::RotatePoint(CTilePt &in, CTilePt &out, int width, int height, u32 direction)
{
    if (!(direction & 6)) {
        out.SetX(in.GetXOutOfLine());
        out.SetY(in.GetYOutOfLine());
        return 1;
    }
    int halfWidth = width / 2;
    int halfHeight = height / 2;
    int x = in.GetXOutOfLine() - halfWidth;
    int y = in.GetYOutOfLine() - halfHeight;
    int newX = 0;
    int newY = 0;
    switch (direction) {
    case 6:
        newX = y;
        newY = -x;
        break;
    case 4:
        newX = -x;
        newY = -y;
        break;
    case 2:
        newX = -y;
        newY = x;
        break;
    }
    out.SetX(newX + halfWidth);
    out.SetY(newY + halfHeight);
    return 1;
}

// Puts every object of the recipe on the lot, then has the lot work out its walls and rooms.
int HUTIO::PlaceHut(HutRecipe *recipe, const CTilePt &tile, int direction)
{
    if (recipe && recipe->IsInitialized()) {
        CTilePt place;
        CTilePt rotated;
        CTilePt offset(tile);
        offset.mLevel = 0;
        GetMemoryMeterWin(&_gd)->SkipPollMemoryLevels(true);
        for (NLIteratorPtrType *position = recipe->mObjects.Head(); position; position = position->mNext) {
            HRObjectRecord *record = (HRObjectRecord *)position->mValue;
            if (record->mGUID) {
                RotatePoint(record->mTile, rotated, recipe->mWidth, recipe->mHeight, direction);
                place = rotated + offset;
                AddObject(place, record->mRotation + direction, record->mGUID);
            }
        }
        GetMemoryMeterWin(&_gd)->SkipPollMemoryLevels(false);
        GetFixedWorld()->CommitWallChanges();
        GetFixedWorld()->ComputeRooms(0);
        if (_globals.mHouse->mObjects)
            _globals.mHouse->mObjects->ReOrientHouse(false);
        _globals.RecalcHouse();
        return 1;
    }
    return 0;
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

// Makes the object that stands for the hut while the player places it: GUID 0x437, with a part
// for each of the hut's tiles, counted from the hut's middle.
int HUTIO::MakeHutPlacementObject(HutRecipe *recipe)
{
    if (!recipe || !recipe->IsInitialized())
        return 0;
    int made = 1;
    ObjectModule *module = GetObjectModule();
    ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(0x437);
    int halfWidth = recipe->mWidth / 2;
    int halfHeight = recipe->mHeight / 2;
    GetMemoryMeterWin(&_gd)->SkipPollMemoryLevels(true);
    mPlacementObject = 0;
    for (CTilePt *tile = recipe->mTiles.begin(); tile != recipe->mTiles.end(); ++tile) {
        cXMTObject *part = new cXMTObject(selector, mPlacementObject, module);
        if (!part) {
            made = 0;
            continue;
        }
        if (!mPlacementObject)
            mPlacementObject = part;
        module->AddObject(part, 0, 0);
        part->Initialize();
        Globs::pEORGlobals->AllocInstance(part);
        part->mPartPos[0] = tile->GetXOutOfLine() - halfWidth;
        part->mPartPos[1] = tile->GetYOutOfLine() - halfHeight;
        part->mPartPos[2] = 0;
        part->SetData(1, 0);
        part->SetData(0x2a, 2);
        part->SetData(4, 1);
    }
    GetMemoryMeterWin(&_gd)->SkipPollMemoryLevels(false);
    if (mPlacementObject)
        mPlacementObject->AssignOffsets();
    else
        made = 0;
    return made;
}

// Wii: cFixedWorld::IsBuildable, a function; inlined on PS2. Bits 5 and 7 rule a tile out.
static inline int IsBuildable(cFixedWorld *world, const CTilePt &tile)
{
    u8 flags = world->GetFlags(tile);
    int buildable = 0;
    if ((flags & 1) && !(flags & 0x20) && !(flags & 0x80))
        buildable = 1;
    return buildable;
}

// Wii: cXObject::IsDoor, IsGate and IsWindow, by the portal tree and the height.
static inline int HasPortalTree(cXObject *object)
{
    return object->mSelector->GetFnTable()->HasFunction(kObjEntryPortal);
}

static inline bool IsDoor(cXObject *object)
{
    bool door = false;
    if (object->GetTypeOutOfLine() == 8 && object->GetHeightOutOfLine() == 2 && (s16)HasPortalTree(object) != 0)
        door = true;
    return door;
}

static inline bool IsGate(cXObject *object)
{
    bool gate = false;
    if (object->GetTypeOutOfLine() == 8 && object->GetHeightOutOfLine() == 1 && (s16)HasPortalTree(object) != 0)
        gate = true;
    return gate;
}

static inline bool IsWindow(cXObject *object)
{
    bool window = false;
    if (object->GetTypeOutOfLine() == 8 && (s16)HasPortalTree(object) == 0)
        window = true;
    return window;
}

// Whether the hut may stand here. Every tile must be buildable and without walls. An object in
// the way rules it out, except trees and the like (types 2, 9 and 16) and, for a hut with no roof
// of its own, a roof or a single piece of a building.
int HUTIO::IsValidFinalHutLocation(HutRecipe *recipe, const CTilePt &tile, int direction)
{
    if (!mPlacementObject || !recipe || !recipe->IsInitialized())
        return 0;
    int rotation = direction & 6;
    int noRoof = 1;
    mPlacementObject->Pickup();
    for (NLIteratorPtrType *position = recipe->mObjects.Head(); position; position = position->mNext) {
        HRObjectRecord *record = (HRObjectRecord *)position->mValue;
        if (record) {
            int guid = record->mGUID;
            if (guid) {
                ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(guid);
                if (selector && selector->GetDefinition()[9] == 14)
                    noRoof = 0;
            }
        }
    }
    cXMTObject *part;
    for (part = mPlacementObject; part; part = part->GetNextMultiTileObject())
        part->SetData(1, rotation);
    mPlacementObject->AssignOffsets();
    CTilePt place;
    place.SetX(recipe->mWidth / 2 + mPlacementObject->mPartPos[0]);
    place.SetY(recipe->mHeight / 2 + mPlacementObject->mPartPos[1]);
    RotatePoint(place, place, recipe->mWidth, recipe->mHeight, rotation);
    place.SetX(place.GetXOutOfLine() + tile.GetXOutOfLine());
    place.SetY(place.GetYOutOfLine() + tile.GetYOutOfLine());
    FTilePt unused = place.ToFTilePt();
    bool valid = true;
    int pieces = 0;
    cFixedWorld *world = GetFixedWorld();
    for (part = mPlacementObject; part && valid; part = part->GetNextMultiTileObject()) {
        CTilePt offset(part->mPartOffset[0], part->mPartOffset[1], 0);
        CTilePt where = place + offset;
        if (world->HasWalls(where))
            valid = false;
        if (!IsBuildable(world, where))
            valid = false;
        s16 id = GetObjectModule()->GetTileObjectID(where);
        if (id) {
            cXObject *object = GetObjectModule()->GetObjectFromID(id);
            if (object->GetType() != 16 && object->GetType() != 9 && object->GetType() != 2) {
                if (noRoof) {
                    if (object->IsStructure() || IsDoor(object) || IsGate(object) || IsWindow(object))
                        pieces++;
                    else if (!object->IsRoof())
                        valid = false;
                } else {
                    valid = false;
                }
            }
        }
    }
    if (pieces > 1)
        valid = false;
    SetColor(place, mPlacementObject, valid);
    return valid;
}

// Whether every tile of the hut is on the lot, off its edge.
int HUTIO::IsHutPlacementObjectInBounds(HutRecipe *recipe, const CTilePt &tile, int direction)
{
    if (!mPlacementObject || !recipe || !recipe->IsInitialized())
        return 0;
    int rotation = direction & 6;
    int inBounds = 1;
    for (CTilePt *point = recipe->mTiles.begin(); point != recipe->mTiles.end() && inBounds; ++point) {
        CTilePt place(*point);
        RotatePoint(place, place, recipe->mWidth, recipe->mHeight, rotation);
        place.SetX(place.GetXOutOfLine() + tile.GetXOutOfLine());
        place.SetY(place.GetYOutOfLine() + tile.GetYOutOfLine());
        if (GetFixedWorld()->OutOfBounds(place))
            inBounds = 0;
    }
    return inBounds;
}

// Moves the placement object there and says whether the hut could be built on the spot.
int HUTIO::PlaceHutPlacementObject(HutRecipe *recipe, const CTilePt &tile, int direction)
{
    if (!IsHutPlacementObjectInBounds(recipe, tile, direction))
        return 0;
    int valid = IsValidFinalHutLocation(recipe, tile, direction);
    CTilePt place;
    place.SetX(recipe->mWidth / 2 + mPlacementObject->mPartPos[0]);
    place.SetY(recipe->mHeight / 2 + mPlacementObject->mPartPos[1]);
    RotatePoint(place, place, recipe->mWidth, recipe->mHeight, direction & 6);
    place.SetX(place.GetXOutOfLine() + tile.GetXOutOfLine());
    place.SetY(place.GetYOutOfLine() + tile.GetYOutOfLine());
    FTilePt where = place.ToFTilePt();
    GetMemoryMeterWin(&_gd)->SkipPollMemoryLevels(true);
    mPlacementObject->Place(where, 1, 0, 0);
    GetMemoryMeterWin(&_gd)->SkipPollMemoryLevels(false);
    return valid;
}

// Wii: ShadeModelToShowValidState, in the interactors.
namespace InteractorModule {
void ShadeModelToShowValidState(cXObject *object, bool valid); // 0x153B50
}

// Lights each part of the placement object: bit 1 where the hut may stand, bit 2 where not.
// A hut that may not stand still shows its buildable tiles as good.
void HUTIO::SetColor(const CTilePt &tile, cXMTObject *object, bool valid)
{
    if (field_0x4)
        InteractorModule::ShadeModelToShowValidState(field_0x4, valid);
    cFixedWorld *world = GetFixedWorld();
    for (cXMTObject *part = object->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
        bool good = valid;
        if (!good) {
            CTilePt where = tile + CTilePt(part->mPartOffset[0], part->mPartOffset[1], 0);
            if (!world->OutOfBounds(where) && IsBuildable(world, where))
                good = true;
        }
        ISimInstance *instance = (ISimInstance *)part->GetISimInstance();
        instance->SetHighlight(2, good);
        instance->SetHighlight(4, !good);
    }
}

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
