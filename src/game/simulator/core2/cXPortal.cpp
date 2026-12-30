#include "game/simulator/core2/cXPortal.h"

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
