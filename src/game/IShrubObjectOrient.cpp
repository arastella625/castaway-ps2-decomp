#define CTILEPT_DECLARE_ONLY
#include "game/EHouse.h"
#include "game/ISimsObjectModel.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core/cXObject.h"

// Wii: IsShrubId, inlined on PS2. An object whose first graphic is the hedge's model.
// The number of inline functions here matters: with fewer, the compiler keeps the iterators'
// addresses in registers across the loops below.
static inline VECTOR<ObjAnimDef> *GetAnimDefs(cXObject *object) { return *(VECTOR<ObjAnimDef> **)&object->GetDef()[0x60]; }
static inline u32 GetModelID(const ObjAnimDef &def) { return def.mModelID; }
static inline const ObjAnimDef &GetDefAt(const VECTOR<ObjAnimDef> &defs, int i) { return defs[i]; }
static inline bool IsShrubId(cXObject *object)
{
    bool shrub = false;
    if (object && object->GetDef() && GetAnimDefs(object) && GetAnimDefs(object)->size() > 0
        && GetModelID(GetDefAt(*GetAnimDefs(object), 0)) == 0xBFB9EE2A)
        shrub = true;
    return shrub;
}

static inline ObjectIterator TileObjects(const CTilePt &tile) { return ObjectIterator(tile, ObjectIterator::kAll); }

// Turns the shrub a quarter and stretches it towards each neighbour that is a shrub too, so a row
// of them closes up into a hedge.
void IShrubObject::SetObjOrient()
{
    f32 x = mHouse->mPos.x;
    f32 y = mHouse->mPos.y;
    CTilePt tile = mObject->GetCTilePt();
    f32 scaleX = 1.0f;
    f32 scaleY = 1.0f;
    if (tile.GetXOutOfLine() >= 0 && tile.GetXOutOfLine() <= gFixedWorld->GetXSize()
        && tile.GetYOutOfLine() >= 0 && tile.GetYOutOfLine() <= gFixedWorld->GetYSize()) {
        TileWalls walls = gFixedWorld->GetWall(tile);
        bool alongY = false;
        bool alongX = false;
        for (ObjectIterator left = TileObjects(CTilePt(tile.GetXOutOfLine() - 1, tile.GetYOutOfLine(), 1));
             !left.finished(); ++left) {
            if (IsShrubId(*left)) {
                alongX = true;
                break;
            }
        }
        for (ObjectIterator below = TileObjects(CTilePt(tile.GetXOutOfLine(), tile.GetYOutOfLine() + 1, 1));
             !below.finished(); ++below) {
            if (IsShrubId(*below)) {
                alongY = true;
                break;
            }
        }
        for (ObjectIterator right = TileObjects(CTilePt(tile.GetXOutOfLine() + 1, tile.GetYOutOfLine(), 1));
             !right.finished(); ++right) {
            if (IsShrubId(*right)) {
                alongX = true;
                break;
            }
        }
        for (ObjectIterator above = TileObjects(CTilePt(tile.GetXOutOfLine(), tile.GetYOutOfLine() - 1, 1));
             !above.finished(); ++above) {
            if (IsShrubId(*above)) {
                alongY = true;
                break;
            }
        }
        if (alongY)
            scaleX = 1.32f;
        if (alongX)
            scaleY = 1.32f;
    }
    ApplyMatrix(1.57079637f, EVec3(tile.GetXOutOfLine() + x, tile.GetYOutOfLine() + y, 0.0f),
                EVec3(scaleX, scaleY, 1.0f));
}
