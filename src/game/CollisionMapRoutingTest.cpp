#include "common/EGlobal.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "engine/graphics/RaycastLastHit.h"
#include "game/EHouse.h"
#include "game/level/ERLevel.h"

extern "C" f32 fabsf(f32 x);

// Name ours.
static inline f32 Clamp01(f32 value)
{
    return value >= 0.0f ? value <? 1.0f : 0.0f;
}

// Wii's name. Where the way from a routable hit to one that isn't crosses the edge their two
// triangles share, or passes through the one corner they share. Then a tenth of the way back, and
// true if there is ground there.
// BUG: both divisions take only the second product; the brackets are missing. With one shared
// corner the y is the second one's, which was not set.
bool CollisionMap::TestForRoutingBoundary(const RaycastLastHit &good, const RaycastLastHit &bad,
                                          f32 &radius, EVec2 &edge)
{
    EVec3 shared[3];
    EVec3 from(good.mPosition);
    EVec3 to(bad.mPosition);
    bool found = false;
    switch (RaycastLastHit::CoincidenceTest(good, bad, shared, _globals.mHouse->GetRLevel())) {
    case 0:
        break;
    case 2: {
        f32 x = from.x;
        f32 y = from.y;
        f32 dy, dx, ay, ax, bx, by;
        dx = to.x - x;
        dy = to.y - y;
        ax = x - shared[0].x;
        ay = y - shared[0].y;
        bx = shared[1].x - shared[0].x;
        by = shared[1].y - shared[0].y;
        f32 cross = by * dx - bx * dy;
        if (cross != 0.0f) {
            f32 t = bx * ay - bx * ax / cross;
            f32 u = dx * ay - dy * ax / cross;
            if (fabsf(t) >= -0.001f && fabsf(t) < 1.001f && fabsf(u) >= -0.001f && fabsf(u) < 1.001f) {
                t = Clamp01(t);
                u = Clamp01(u);
                edge.x = x + t * dx;
                edge.y = y + u * dy;
                found = true;
            }
        }
        break;
    }
    case 1: {
        f32 slope = (to.y - from.y) / (to.x - from.x);
        f32 y = slope * shared[0].x + (from.y - slope * from.x);
        if (fabsf(shared[0].y - y) < 0.001f) {
            edge.x = shared[0].x;
            edge.y = shared[1].y;
            found = true;
        }
        break;
    }
    }
    if (found) {
        EVec2 start(from.x, from.y);
        EVec2 way = edge - start;
        edge = start + way * 0.9f;
        f32 height;
        if (!ERLevel::FindOuterLotIntersectionDown(EVec3(edge.x, edge.y, 0.0f), 1000.0f, height, &m_lastHit))
            found = false;
    }
    return found;
}
