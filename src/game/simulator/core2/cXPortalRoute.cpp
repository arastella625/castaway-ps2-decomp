#include "game/simulator/core2/cXPortal.h"

#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"

// A Sim starts through a portal. A planned one (1001 to 1100) becomes the one in use, 1101. One
// that wasn't planned takes the next number after the highest planned in its room.
void cXPortal::BeginningPortalTree(ObjectModule *module, cXObject *object, cXPortal *portal)
{
    s16 route = object->GetData(6);
    f32 score = portal->GetRouteScore(route);
    if (score >= 1001.0f && score <= 1100.0f) {
        portal->SetRouteScore(route, 1101.0f);
        portal->GetOtherSide()->SetRouteScore(route, 1101.0f);
    } else if (score != 1101.0f) {
        u16 room = object->GetRoom();
        int count = module->GetNumPortals();
        f32 next = 1001.0f;
        for (int i = 0; i < count; i++) {
            cXPortal *other = module->GetPortal(i);
            if (other->GetRoom() == room) {
                f32 used = other->GetRouteScore(route);
                if (used >= 1001.0f && used <= 1100.0f && used >= next)
                    next = used + 1.0f;
            }
        }
        portal->SetRouteScore(route, next);
        portal->GetOtherSide()->SetRouteScore(route, next);
    }
}

// The portal out of the object's room with the shortest way to dest. A portal's score is the
// walk to it, from it to one of the portals of dest's room and on to dest; 10000 has no way.
cXPortal *cXPortal::FindBestPortal(ObjectModule *module, cXObject *object, cXObject *dest)
{
    s16 route = object->GetData(6);
    if (route == 0)
        return 0;
    cXPortal *best = 0;
    int count = module->GetNumPortals();
    u16 fromRoom = object->GetRoom();
    u16 toRoom = dest->GetRoom();
    for (int i = 0; i < count; i++) {
        cXPortal *portal = module->GetPortal(i);
        if (portal->GetRoom() != fromRoom)
            continue;
        f32 score = portal->GetRouteScore(route);
        if (score == 10001.0f) {
            portal->SetRouteScore(route, 10000.0f);
            f32 toPortal;
            if (fromRoom == 0)
                toPortal = object->CalcDistanceWithPentalties(portal);
            else
                toPortal = object->CalcShortDistance(portal);
            for (int j = 0; j < count; j++) {
                cXPortal *last = module->GetPortal(j);
                if (last->GetRoom() != toRoom)
                    continue;
                f32 used = last->GetRouteScore(route);
                if (used != 10001.0f && used > 1000.0f)
                    continue;
                f32 between = portal->GetDistToPortal(last);
                if (between == 10000.0f)
                    continue;
                if (portal->GetOtherSide()->GetDistToPortal(last) > between)
                    continue;
                f32 toDest;
                if (toRoom == 0)
                    toDest = last->CalcDistanceWithPentalties(dest);
                else
                    toDest = last->CalcShortDistance(dest);
                score = toPortal + between + toDest;
                if (score > 1000.0f)
                    score = 1000.0f;
                if (score < portal->GetRouteScore(route))
                    portal->SetRouteScore(route, score);
            }
            score = portal->GetRouteScore(route);
        }
        if (score == 10000.0f || score == 1101.0f)
            continue;
        if (!best || score < best->GetRouteScore(route))
            best = portal;
    }
    return best;
}

// The shortest way from this portal to another, room by room. The first call for a route works out every
// portal's score from this one (Dijkstra's method: the open portal with the lowest score is next, and each
// step costs the distance plus 1); later calls only read the score.
f32 cXPortal::GetDistToPortal(cXPortal *portal)
{
    s16 route = GetData(6);
    if (route == 0) {
        route = FindAvailRouteID(mModule);
        SetData(6, route);
        ClearRoute(mModule, route, 10001.0f);
    }
    if (mRouteScores.size() < route || GetRouteScore(route) == 10001.0f) {
        ClearRoute(mModule, route, 10000.0f);
        SetRouteScore(route, 0.0f);
        eastl::vector<cXPortal *, eastl::allocator> open(eastl::allocator(0));
        open.push_back(this);
        while (open.size() != 0) {
            int nearest = open.size() - 1;
            for (int i = nearest - 1; i >= 0; i--) {
                if (open[i]->GetRouteScore(route) < open[nearest]->GetRouteScore(route))
                    nearest = i;
            }
            cXPortal *from = open[nearest];
            open.erase(&open[nearest]);
            cXPortal *through = from->GetOtherSide();
            int count = mModule->GetNumPortals();
            for (int i = 0; i < count; i++) {
                cXPortal *next = mModule->GetPortal(i);
                if (next->GetRoom() != from->GetRoom() && next != through)
                    continue;
                f32 score = next->GetRouteScore(route);
                if (score > from->GetRouteScore(route)) {
                    score = from->GetRouteScore(route) + from->CalcShortDistance(next) + 1.0f;
                    if (score < next->GetRouteScore(route)) {
                        next->SetRouteScore(route, score);
                        open.push_back(next);
                    }
                }
            }
        }
    }
    return portal->GetRouteScore(route);
}
