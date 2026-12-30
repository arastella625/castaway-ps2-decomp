// The game calls CTilePt's members here.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core2/cXPortal.h"

#include "game/simulator/core/FixedWorld.h"

// Each part of a door that has a wall style gives it to the wall piece it stands in. A wall with a
// style of its own keeps the kind: 2 and 12 to 16 are the plain ones, 17 to 21 the same with a
// door in them.
void cXPortal::ApplyWallStyle(bool a)
{
    cFixedWorld *world = GetFixedWorld();
    for (cXMTObject *part = GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
        cXPortal *object = part->GetPortal();
        int style = object->mDef[0x2e];
        if (style) {
            int segment = object->GetRequiredSegment();
            if (segment) {
                CTilePt tile = object->GetCTilePt();
                if (!world->OutOfBounds(tile)) {
                    TileWalls walls = world->GetWall(tile);
                    if (walls.HasWall(segment)) {
                        switch (walls.GetStyle(segment)) {
                        case 2:
                        case 17:
                            style = 17;
                            break;
                        case 12:
                        case 18:
                            style = 18;
                            break;
                        case 13:
                        case 19:
                            style = 19;
                            break;
                        case 14:
                        case 20:
                            style = 20;
                            break;
                        case 16:
                        case 21:
                            style = 21;
                            break;
                        }
                        walls.SetStyle(style, segment);
                        world->SetWall(tile, walls);
                    }
                }
            }
        }
    }
}
