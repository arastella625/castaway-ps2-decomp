#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"

// Wii: cXObject::HierGetSite, inlined on PS2.
static inline void HierGetSite(cXObject *object, HierarchySite *site)
{
    site->mObject = object->mModule->GetObjectFromID(object->GetData(0x1a));
    CTilePt tile = object->GetCTilePt();
    site->mValid = GetFixedWorld()->OutOfBounds(tile) ^ 1;
    site->mSlot = object->GetData(0xe);
    site->mTile = object->GetLocationRef();
    site->mLevel = object->mLevel;
}

HierarchySite::HierarchySite(cXObject *object)
{
    HierGetSite(object, this);
}
