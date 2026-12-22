#include "game/simulator/core2/cXPortal.h"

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
