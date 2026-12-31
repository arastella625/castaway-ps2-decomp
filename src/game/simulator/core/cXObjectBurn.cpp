#include "game/simulator/core/cXObject.h"

#include "game/animation/SAnimator2.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/ObjDefinition.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core2/TreeSim.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/objectdata/XObjLang.h"

#define OBJECT_ERROR_CHECK(condition, code) TREE_CHECK(this, condition, code, return -1)

int StartFireAtObjectLoc(cXObject *object, ObjSelector *selector); // 0x22A090

// The fire object's GUID, and how many fires there can be. Names ours.
enum { kFireGUID = 0x24c95f99, kMaxFires = 0x1e };

// Primitive 0x1C's operand. Wii: BurnParam.
class BurnParam {
public:
    u8 mWhere; // 0x00  1: the tile in front of the stack object, not its own. Name ours
    u8 mFlags; // 0x01

    // Wii's name.
    int GetAllowBusyObjects() const { return mFlags & 1; }
};

// Wii's names, functions of cXObject there.
static inline int CanBurn(cXObject *object) { return ((u16)object->mVars[0x28] >> 5) & 1; }
static inline int IsFireproof(cXObject *object) { return ((u16)object->mVars[8] >> 11) & 1; }

// Wii: cXMTObject::IsDynamic, 0x250660, inlined here.
static inline int IsDynamicInline(cXMTObject *part)
{
    return (s16)part->mSelector->GetFnTable()->HasFunction(8) != 0;
}

// Wii: IsDoorStyle, a function there.
static inline int IsDoorStyle(int style)
{
    int door = 0;
    if (style == 3 || style == 5 || style == 6 || style == 0xf || style == 0x17)
        door = 1;
    return door;
}

// Sets the stack object on fire, or the floor where it is. Nothing burns twice, next to something
// fireproof, through a wall, or when thirty fires burn already.
int cXObject::TryBurn(StackElem *elem, XPrimParam *primParam)
{
    BurnParam *param = (BurnParam *)primParam;
    cXObject *object = mModule->GetObjectFromID(elem->mStackObject);
    OBJECT_ERROR_CHECK(object, 0x15);
    if (!object->IsInWorld())
        return 0;
    ObjSelector *fire = mSelector->mFolder->GetSelectorByGUIDInline(kFireGUID);
    FTilePt location(object->GetLocationRef());
    int level = object->mLevel;
    if (param->mWhere == 1) {
        FTilePt front(object->GetLocationRef());
        front += FTilePt(object->mVars[1]);
        location = front;
        level = object->mLevel;
    }
    CTilePt tile(location, level);
    if (GetFixedWorld()->OutOfBounds(tile))
        return 0;
    if (param->mWhere == 1) {
        TileWalls walls = GetFixedWorld()->GetWall(tile);
        int segment = TileWalls::RotateSegment(8, object->mVars[1] / 2);
        if (walls.HasWall(segment) && !IsDoorStyle(walls.GetStyle(segment)))
            return 0;
        if (walls.HasDiagonal())
            return 0;
    }
    object = 0; // from here, what is there to burn
    for (ObjectIterator it(tile, ObjectIterator::kAll); !it.finished(); ++it) {
        if (CanBurn(*it))
            object = *it;
        if (IsFireproof(*it) || (*it)->GetSelector() == fire)
            return 0;
    }
    int fires = 0;
    for (cXObject *each = GetObjectModule()->GetFirst(); each; each = each->GetNext()) {
        if (((ObjDefinition *)each->mDef)->mGUID == kFireGUID)
            fires++;
    }
    if (fires + 1 > kMaxFires)
        return 0;
    if (!object) {
        OBJECT_ERROR_CHECK(fire->IsPreloaded(), 0x44);
        s16 id = mModule->MakeNewOutOfWorldObject(fire, 0);
        if (!id)
            return 0;
        cXObject *made = mModule->GetObjectFromID(id);
        if (made->CanPlace(location, level, 0, 0)) {
            made->Place(location, level, 0, 0);
            return 1;
        }
        mModule->KillObject(id);
        return 0;
    }
    if (!CanBurn(object))
        return 0;
    if (!param->GetAllowBusyObjects()) {
        if (object->IsOccupied())
            return 0;
        if (object->mVars[0x3e] > 0)
            return 0;
    }
    if (object->IsMultiTile()) {
        cXMTObject *part = object->GetMTObject();
        int parts = 0;
        if (IsDynamicInline(part))
            return 0;
        for (part = part->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject())
            parts++;
        if (parts + fires > kMaxFires)
            return 0;
        part = object->GetMTObject();
        if (!IsDynamicInline(part)) {
            long started = 0;
            for (part = part->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
                if (StartFireAtObjectLoc(part, fire) == 1 && !started)
                    started = 1;
            }
            int result = 0;
            if (started)
                result = 1;
            return result;
        }
    } else {
        if (object->GetType() == 2) {
            FTilePt where(object->GetLocationRef());
            int whereLevel = object->mLevel;
            int outfit = 0;
            cXPerson *person = object->GetPerson();
            if (person && person->mAnimator)
                outfit = ((SAnimator2 *)person->mAnimator)->mOutfit;
            object->Cleanup(0);
            if (person && person->mAnimator)
                ((SAnimator2 *)person->mAnimator)->mOutfit = outfit;
            where.CenterOnTile();
            object->Place(where, whereLevel, 0, 0);
            object->ForceLocation();
        }
        return StartFireAtObjectLoc(object, fire);
    }
    return 0;
}

// The HUD's data primitive does nothing here.
long cXObject::TryHUDData(StackElem *elem, XPrimParam *param)
{
    return 1;
}
