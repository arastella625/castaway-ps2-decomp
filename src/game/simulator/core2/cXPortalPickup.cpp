// The game calls CTilePt's members here.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core2/cXPortal.h"

#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/ObjectModule.h"

// A door that is picked up takes the wall pieces it stood in with it.
void cXPortal::Pickup()
{
    cFixedWorld *world = GetFixedWorld();
    for (cXMTObject *part = GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
        cXPortal *object = part->GetPortal();
        if (object->mDef[0x2e]) {
            int segment = object->GetRequiredSegment();
            if (segment) {
                CTilePt tile(object->GetLocationRef(), object->GetLevelOutOfLine());
                if (!world->OutOfBounds(tile)) {
                    TileWalls walls = world->GetWall(tile);
                    if (walls.HasWall(segment)) {
                        walls.RemoveWall(segment);
                        world->SetWall(tile, walls);
                    }
                }
            }
        }
    }
    cXMTObject::Pickup();
    DirtyAllRoutes(mModule);
}
