#define CTILEPT_DECLARE_ONLY // the game calls the constructor and destructor here
#include "game/Intersection.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"

// Wii: EVec2's operators, inlined on PS2.
static inline EVec2 Minus(const EVec2 &a, const EVec2 &b)
{
    return EVec2(a.x - b.x, a.y - b.y);
}
static inline EVec2 Plus(const EVec2 &a, const EVec2 &b)
{
    return EVec2(a.x + b.x, a.y + b.y);
}
static inline EVec2 Negative(const EVec2 &v)
{
    return EVec2(-v.x, -v.y);
}
static inline f32 Dot(const EVec2 &a, const EVec2 &b)
{
    return a.x * b.x + a.y * b.y;
}

// Wii: IsDoor, inlined on PS2; cXObject.cpp has the same body.
static inline bool IsDoor(cXObject *object)
{
    bool door = false;
    if (object->GetTypeOutOfLine() == 8 && object->GetHeightOutOfLine() == 2
        && (s16)object->mSelector->GetFnTable()->HasFunction(kObjEntryPortal) != 0)
        door = true;
    return door;
}

// The tiles the circle passes over, and each object on them that blocks people. The points have
// x and y swapped, as tiles do. With `slide` the answer is where the circle ends after sliding
// along the object, else where it meets it.
bool CollisionMap::DoesCollideObject(const EVec2 &from, const EVec2 &to, f32 radius, bool slide, EVec2 &hit)
{
    EVec2 start(from.y, from.x);
    EVec2 end(to.y, to.x);
    EVec2 low;
    EVec2 high;
    if (start.x < end.x) {
        low.x = start.x - radius;
        high.x = end.x + radius;
    } else {
        low.x = end.x - radius;
        high.x = start.x + radius;
    }
    if (start.y < end.y) {
        low.y = start.y - radius;
        high.y = end.y + radius;
    } else {
        low.y = end.y - radius;
        high.y = start.y + radius;
    }
    ObjectModule *module = GetObjectModule();
    bool found = false;
    Intersection first;
    Intersection here;
    EVec2 a;
    EVec2 b;
    for (int x = (int)low.x; x <= (int)high.x; x++) {
        for (int y = (int)low.y; y <= (int)high.y; y++) {
            CTilePt tile(x, y, 0);
            cXObject *object = module->GetObjectFromID(module->GetTileObjectID(tile));
            while (object) {
                if (!object->CanIntersectPeople() && object->IsInWorldOutOfLine() && !object->IsPerson()
                    && !IsDoor(object)) {
                    FTileRect rect;
                    object->ComputeRect(object->GetLocationRef(), &rect);
                    a.x = (f32)rect.mMinX * 0.0625f;
                    a.y = (f32)rect.mMinY * 0.0625f;
                    b.x = (f32)rect.mMaxX * 0.0625f;
                    b.y = (f32)rect.mMaxY * 0.0625f;
                    if (GetCircleRectangleIX(start, radius, Minus(end, start), a, b, here)) {
                        found = true;
                        first.AssignIfCloser(here);
                    }
                }
                object = object->GetNextObjectSiblingOutOfLine();
            }
        }
    }
    if (found) {
        EVec2 move = Minus(to, from);
        if (slide) {
            EVec2 normal(first.mNormal.y, first.mNormal.x);
            EVec2 back = normal * Dot(Negative(move), normal) * (1.0f - first.mTime);
            back.x *= 1.01f;
            back.y *= 1.01f;
            hit = Plus(to, back);
        } else {
            hit = Plus(from, move * first.mTime);
        }
    }
    return found;
}
