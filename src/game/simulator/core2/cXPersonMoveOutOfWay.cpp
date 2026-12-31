#include "game/simulator/core2/cXPerson.h"

#include "game/animation/SAnimator2.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/objectdata/XObjLang.h"

int IsAskedToMove(cXPerson *person); // 0x1ABF80

// Sends the Sim a few tiles away: an object made for it (0x7C4) goes where the Sim is, with a
// routing slot of one to five tiles around it, and the Sim gets the action to walk to that slot.
// Bit 0 of person data 0x17 says that it was asked.
int cXPerson::MoveOutOfWay(int priority)
{
    if (IsAskedToMove(this))
        return 0;
    ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(0x7c4);
    if (!selector)
        return 0;
    s16 id = mModule->MakeNewOutOfWorldObject(selector, 0);
    if (!id)
        return 0;
    cXObject *object = mModule->GetObjectFromID(id);
    if (!object->CanPlace(GetLocationRef(), mLevel, 0, 0))
        return 0;
    object->Place(GetLocationRef(), mLevel, 0, 0);
    RoutingSlot slot;
    slot.AllowDirection(0);
    slot.AllowDirection(2);
    slot.AllowDirection(4);
    slot.AllowDirection(6);
    slot.mFlags |= 0x100; // Wii: AllowAnyRotation
    slot.SetDistances(0x10, 0x50, 0x10);
    slot.mFacing = -3; // Wii: AllowAnyFacing
    slot.mMultiplier[0] = 1;
    slot.mFlags |= 0x2000; // Wii: SetHasRandomScoring
    object->mRoutingSlots[0] = slot;
    InteractionStorage storage;
    Interaction *action = (Interaction *)&storage;
    action->ConstructOutOfLine(this, object, 3, priority);
    if (!AddAction(action)) {
        mModule->KillObject(id);
        action->DestroyOutOfLine(2);
        return 0;
    }
    SetPersonData(0x17, GetPersonData(0x17) | 1);
    action->DestroyOutOfLine(2);
    return 1;
}

#ifdef NON_MATCHING
static inline int WholeXDelta(const FTilePt &a, const FTilePt &b)
{
    int d = a.mX - b.mX;
    if (d > -1)
        return d;
    return -d;
}
static inline int WholeYDelta(const FTilePt &a, const FTilePt &b)
{
    int d = a.mY - b.mY;
    if (d > -1)
        return d;
    return -d;
}
static inline bool IsSame(const FTilePt &a, const FTilePt &b) { return a.mX == b.mX && a.mY == b.mY; }

// Wii's name. The Sim moves off another's path: from where the path enters the Sim's footprint and where it
// leaves it comes a direction, and the slot of the object made for this lets the Sim stand to either side. When
// no route leads there, straight on and further away is allowed too.
// 2 of 483 words differ: the copy of the slot saves its vtable pointer at 0x20 on the stack, where `rect` was,
// and here at 0x150. Tried: the scopes of the rectangle, the points, the route and the tile list, a setter for
// the slot, copies through constructors and assignments.
int cXPerson::MoveOutOfWay(XRoute *route, TileList &path)
{
    if (IsAskedToMove(this))
        return 0;
    if (path.size() < 2)
        return 0;
    XRoute *mine = GetCurrentRoute();
    if (mine && mine->mMovingPerson)
        return 0;
    FTilePt start(0, 0);
    FTilePt end(0, 0);
    {
        FTileRect rect = mRect;
        int found = 0;
        FTilePt *from = path.begin();
        FTilePt *to = from + 1;
        while (to != path.end() && found < 2) {
            int dx = WholeXDelta(*to, *from);
            int dy = WholeYDelta(*to, *from);
            f32 step;
            if (dx > dy)
                step = 1.0f / (dx + 1);
            else
                step = 1.0f / (dy + 1);
            for (f32 t = 0.0f; t < 1.0f; t += step) {
                FTilePt point(*from, *to, t);
                if (rect.ContainsPt(point)) {
                    if (found == 0) {
                        start = point;
                        found = 1;
                    }
                } else if (found == 1) {
                    end = point;
                    found = 2;
                    break;
                }
            }
            from = to;
            to++;
        }
        if (found < 1) {
            start = path[0];
            end = GetLocationRef();
        } else if (found < 2)
            end = *from;
    }
    ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(0x7c4);
    if (!selector)
        return 0;
    s16 id = mModule->MakeNewOutOfWorldObject(selector, 0);
    if (!id)
        return 0;
    cXObject *object = mModule->GetObjectFromID(id);
    if (!object->CanPlace(GetLocationRef(), mLevel, 0, 0))
        return 0;
    object->Place(GetLocationRef(), mLevel, 0, 0);
    RoutingSlot slot;
    int direction;
    {
        FTilePt delta = end;
        delta -= start;
        FTilePt zero(0, 0);
        if (IsSame(delta, zero))
            return 0;
        direction = FTilePt(0, 0).GetApproximateDirection(delta);
    }
    slot.AllowDirection((direction + 2) % 8);
    slot.AllowDirection((direction + 6) % 8);
    slot.mFlags |= 0x100; // Wii: AllowAnyRotation
    slot.SetDistances(0x10, 0x50, 0x10);
    slot.SetResolution(8);
    slot.AllowAnyFacing();
    slot.mMultiplier[0] = 1;
    slot.mFlags |= 0x2000; // Wii: SetHasRandomScoring
    {
        XRoute test(this, object, &slot);
        test.BuildGoalList();
        TileList tiles;
        if (!test.FindPath(tiles, 500)) {
            slot.AllowDirection(direction % 8);
            slot.SetDistances(0x10, 0x50, 0x50);
        }
    }
    object->mRoutingSlots[0] = slot;
    int priority = route->mStart->GetPerson()->GetPersonData(14);
    InteractionStorage storage;
    ((Interaction *)&storage)->ConstructOutOfLine(this, object, 3, priority);
    if (!AddAction((Interaction *)&storage)) {
        mModule->KillObject(id);
        ((Interaction *)&storage)->DestroyOutOfLine(2);
        return 0;
    }
    SetPersonData(0x17, GetPersonData(0x17) | 1);
    route->mMovingPerson = this;
    route->field_0x98 = storage.words[12]; // Wii: GetID
    route->mMoveSuccess = 0;
    ((Interaction *)&storage)->DestroyOutOfLine(2);
    return 1;
}
#endif
