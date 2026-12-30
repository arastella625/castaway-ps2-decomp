#define CTILEPT_DECLARE_ONLY
#include "game/EHouse.h"
#include "game/EIObjTileBoundRect.h"
#include "game/ERoom.h"
#include "game/ISimsObjectModel.h"
#include "game/level/EILight.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core2/cXPortal.h"

// cXObject::IsWindow, as in PlaceManipulator.cpp.
static inline bool IsWindow(cXObject *object)
{
    bool window = false;
    if (object->GetTypeOutOfLine() == 8 && (s16)object->GetSelector()->GetFnTable()->HasFunction(kObjEntryPortal) == 0)
        window = true;
    return window;
}

static inline bool OutOfBounds(const cFixedWorld *world, const CTilePt &tile)
{
    if (tile.mX < 1 || tile.mX >= world->mXSize - 1 || tile.mY < 1 || tile.mY >= world->mYSize - 1)
        return true;
    return false;
}

// The model goes to the tile of the last part that has a model of its own; without one, to the middle
// of the parts, or to this part's tile where the object is a dynamic one.
void ISimsMultiTileObjectModel::SetObjOrient()
{
    cXObject *object = mObject;
    cXMTObject *part = object->GetMTObject();
    cXMTObject *first = part->mFirstPart;
    if (!first)
        first = part;
    f32 rotation = object->GetData(1) * 0.785398163f;
    EVec2 pos(-1.0f);
    cXMTObject *p = first;
    cXMTObject *found = 0;
    int count = 0;
    for (; p; p = p->mNextPart) {
        const s16 *def = p->GetDef();
        if (def && def[0x1d] > 0) {
            found = p;
            count++;
        }
    }
    if (count) {
        pos.Set(found->GetCTilePt().GetXf(), found->GetCTilePt().GetYf());
    } else if (!part->IsDynamic()) {
        EIObjTileBoundRect rect;
        rect.Set(object->GetCTilePt());
        for (; first; first = first->mNextPart)
            rect.AddTilePt(first->GetCTilePt());
        rect.GetCenter(pos);
    } else {
        pos.Set(object->GetCTilePt().GetXf(), object->GetCTilePt().GetYf());
    }
    pos.x += mHouse->mPos.x;
    pos.y += mHouse->mPos.y;
    ApplyMatrix(rotation, EVec3(pos.x, pos.y, 0.0f), EVec3(1.0f));

    cXPortal *portal = mObject->GetPortal();
    if (IsWindow(mObject)) {
        ERoom *walls = mHouse->mWalls;
        int segment = portal->GetRequiredSegment();
        CTilePt tile = mObject->GetCTilePt();
        bool inBounds = OutOfBounds(gFixedWorld, tile);
        inBounds = !inBounds;
        if (inBounds && !segment) {
            TileWalls tileWalls = gFixedWorld->GetWall(tile);
            for (int i = tileWalls.First(); i; i = tileWalls.Next(i)) {
                if (portal->GetDef()[0x2e] == tileWalls.GetStyle(i)) {
                    segment = i;
                    break;
                }
            }
        }
        if (inBounds && segment)
            mWall = walls->GetWallFromTileAndSegment(segment, tile);
        for (int i = 0; i < 2; i++) {
            if (mLights[i])
                mLights[i]->Update();
        }
    }
}
