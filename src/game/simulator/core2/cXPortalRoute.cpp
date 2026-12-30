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
