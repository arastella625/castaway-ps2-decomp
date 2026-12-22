#include "game/simulator/core2/cXPortal.h"

#include "common/ReconBuffer.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"

cXPortal::cXPortal(ObjSelector *selector, cXMTObject *leader, ObjectModule *module)
    : cXMTObject(selector, leader, module), mRouteScores(eastl::allocator())
{
    mPortal = this;
}

cXPortal::~cXPortal()
{
}

// Wii: cXPortal::Place. A placed portal styles the walls it sits in and every route is
// planned again.
void cXPortal::Place(const FTilePt &tile, int level, cXObject *object, int slot)
{
    cXMTObject::Place(tile, level, object, slot);
    ApplyWallStyle(true);
    DirtyAllRoutes(mModule);
}

void cXPortal::Initialize()
{
    cXMTObject::Initialize();
}

u32 cXPortal::ReconType()
{
    return 0x444F4F52;
}

void cXPortal::PostLoad(int version, Globs::TransitionType type)
{
    cXMTObject::PostLoad(version, type);
    if (version < 0x34)
        ApplyWallStyle(true);
}

void cXPortal::DirtyAllRoutes(ObjectModule *module)
{
    int count = module->GetNumPortals();
    for (int i = 0; i < count; i++) {
        eastl::vector<f32, eastl::allocator> &scores = module->GetPortal(i)->mRouteScores;
        for (f32 *it = scores.begin(); it != scores.end(); ++it)
            *it = 10001.0f;
    }
}

// Person data 6 and a portal's attribute 6 hold the route's ID.
int cXPortal::InitPortalRoute(ObjectModule *module, cXObject *object, cXObject *dest)
{
    s16 route = object->GetData(6);
    if (route == 0) {
        route = FindAvailRouteID(module);
        object->SetData(6, route);
    }
    ClearRoute(module, route, 10001.0f);
    return 1;
}

void cXPortal::ClearRoute(ObjectModule *module, s16 route, f32 score)
{
    int count = module->GetNumPortals();
    for (int i = 0; i < count; i++)
        module->GetPortal(i)->SetRouteScore(route, score);
}

// The first ID from 1 that no person and no portal has.
s16 cXPortal::FindAvailRouteID(ObjectModule *module)
{
    int numPeople = module->GetNumPeople();
    int numPortals = module->GetNumPortals();
    for (s16 id = 1; id < 10000; id++) {
        int i;
        for (i = 0; i < numPeople; i++) {
            if (module->GetPeople(i)->GetData(6) == id)
                goto next;
        }
        for (i = 0; i < numPortals; i++) {
            if (module->GetPortal(i)->GetData(6) == id)
                goto next;
        }
        return id;
    next:;
    }
    return 0;
}

void cXPortal::ReconStream(ReconBuffer *buffer, int version, bool b)
{
    cXMTObject::ReconStream(buffer, version, b);
    if (version >= 0xf) {
        int count = mRouteScores.size();
        buffer->ReconInt(&count, 1);
        while ((u32)count < mRouteScores.size())
            mRouteScores.pop_back();
        while ((u32)count > mRouteScores.size())
            mRouteScores.push_back(0.0f);
        if (version > 0x25) {
            buffer->ReconFloat(mRouteScores.begin(), count);
        } else {
            // These saves have ints, which are read and dropped.
            for (int i = 0; i < count; i++) {
                int value = 0;
                buffer->ReconInt(&value, 1);
            }
        }
    }
}

// Wii: GetTreeID, defined in cXObject.cpp.
static inline s16 PortalTree(cXObject *object)
{
    return object->mSelector->GetFnTable()->HasFunction(15);
}

// Wii's name. The next part of the door with a portal tree of its own, 0 when there is none. The
// first call's result isn't used.
cXPortal *cXPortal::GetOtherSide()
{
    PortalTree(this);
    cXPortal *part = this;
    do {
        cXMTObject *next = part->mNextPart ? part->mNextPart : part->mFirstPart;
        part = next->GetPortal();
        if (part == this)
            return 0;
    } while (PortalTree(part) == 0);
    return part;
}

// Wii's name. The portals tried for a route, but for those that failed (1101), can be tried again.
void cXPortal::ClearRouteScores(ObjectModule *module, s16 route)
{
    int count = module->GetNumPortals();
    for (int i = 0; i < count; i++) {
        cXPortal *portal = module->GetPortal(i);
        f32 score = portal->GetRouteScore(route);
        if (score >= 0.0f && score <= 1100.0f)
            portal->SetRouteScore(route, 10001.0f);
    }
}

// Both sides of a door whose tree failed count as far away for this route.
void cXPortal::FailedPortalTree(ObjectModule *module, cXObject *object, cXPortal *portal)
{
    s16 route = object->GetData(6);
    portal->SetRouteScore(route, 1101.0f);
    portal->GetOtherSide()->SetRouteScore(route, 1101.0f);
    ClearRouteScores(module, route);
}
