#include "game/simulator/core2/cXPerson.h"

#include "game/simulator/core/ObjSelector.h"

// Wii's name. The squared distance between two positions, in sixteenths of a tile.
static inline int SquareDist(const FTilePt &a, const FTilePt &b)
{
    int x = a.mX - b.mX;
    int y = a.mY - b.mY;
    return x * x + y * y;
}

// The route starts where the Sim is. A Sim on a chair can get off it on the sides the chair's
// definition allows, so the free side nearest to the destination is taken.
void XRoute::ChooseStartingPoint()
{
    FTilePt start = mStart->GetLocationRef();
    mStartPt = start;
    mExitDirFlag = 0;
    cXObject *chair = mStart->GetContainer();
    if (chair && chair->GetSelector()->GetFnTable()->HasFunction(0x1a)) { // Wii: IsChair
        int exits = chair->mDef[0x42];
        int best = 0;
        int found = 0;
        FTilePt dest = mDest->GetLocationRef();
        for (int i = 0; i < 8; i++) {
            if ((exits >> i) & 1) {
                int direction = (i + chair->GetData(1)) % 8;
                FTilePt tile = start;
                tile += FTilePt(direction);
                int result = EvalTileForGoal(tile, direction);
                if (result == 4 || result == 5) {
                    int distance = SquareDist(dest, tile);
                    if (!found || distance < best) {
                        mStartPt = tile;
                        mExitDirFlag = 1 << i;
                        best = distance;
                        found = 1;
                    }
                }
            }
        }
    }
}
