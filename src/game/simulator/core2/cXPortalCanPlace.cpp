// The game calls CTilePt's members here.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core2/cXPortal.h"

#include "game/simulator/core/FixedWorld.h"

// Wii's name.
static inline bool IsFenceStyle(int style)
{
    return style == 2 || style == 0xc || style == 0xd || style == 0xe || style == 0x10;
}

// Another part than the first asks the first, at the tile that one would get. The wall piece each
// part would stand in is looked up and its style read, but nothing comes of it: a check that was
// taken out, on the Wii too. A door goes to a tile's centre only.
int cXPortal::CanPlace(const FTilePt &tile, int level, cXObject *object, int slot)
{
    if (mFirstPart) {
        FTilePt first = tile;
        first -= FTilePt(mPartOffset[0], mPartOffset[1]);
        return mFirstPart->CanPlace(first, level - mPartOffset[2], object, slot);
    }
    if (!cXMTObject::CanPlace(tile, level, object, slot))
        return 0;
    cFixedWorld *world = GetFixedWorld();
    for (cXMTObject *part = GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
        cXPortal *portal = part->GetPortal();
        if (portal->mDef[0x2e]) {
            int segment = portal->GetRequiredSegment();
            if (segment) {
                CTilePt here(tile, level);
                here.SetX(here.GetXOutOfLine() + portal->mPartOffset[0]);
                here.SetY(here.GetYOutOfLine() + portal->mPartOffset[1]);
                here.SetLevel(level + portal->mPartOffset[2]);
                if (!world->OutOfBounds(here)) {
                    TileWalls walls = world->GetWall(here);
                    int style = walls.GetStyle(segment);
                    if (style == 1 || IsFenceStyle(style)) {
                    }
                }
            }
        }
    }
    FTilePt centre = tile;
    centre.CenterOnTile();
    if (tile != centre) {
        gPlacementError = 3;
        return 0;
    }
    return 1;
}
