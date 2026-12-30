#include "common/EVec2.h"
#include "common/EVec3.h"
#include "game/level/ERLevel.h"

// Wii's name. `good` is on routable ground and `bad` isn't: halves the way between the two
// up to `steps` times for the edge.
void CollisionMap::FindRoutingBoundary(int steps, const RaycastLastHit &good, RaycastLastHit &bad,
                                       f32 radius, const EVec3 &direction, EVec2 &edge)
{
    edge = *(const EVec2 *)&good.mPosition;
    if (!good.mValid || !bad.mValid || !(good.mSurface & 0x10))
        return;
    RaycastLastHit last(bad);
    RaycastLastHit hit(bad);
    edge = *(const EVec2 *)&good.mPosition;
    bool found = false;
    for (int count = steps; count && !found; count--) {
        bool routable = false;
        if (!(hit.mSurface & 0x10)) {
            last = hit;
            found = TestForRoutingBoundary(good, bad, radius, edge);
        } else {
            routable = true;
        }
        if (found) {
            m_lastHit = last;
        } else {
            EVec3 middle;
            f32 height;
            if (routable)
                middle = (hit.mPosition + last.mPosition) * 0.5f;
            else
                middle = (good.mPosition + last.mPosition) * 0.5f;
            ERLevel::FindOuterLotIntersectionDown(middle, 1000.0f, height, &hit);
        }
    }
}
