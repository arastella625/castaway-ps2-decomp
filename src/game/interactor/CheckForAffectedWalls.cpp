// The game calls CTilePt's copies here. A file of its own, since the rebuild takes one function
// with jump tables from each.
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/WallManipulator.h"
#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/EIWallPart.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizerInline.h"
#include "game/interactor/WallToolInline.h"
#include "game/simulator/core/FixedWorld.h"

inline void InteractorModule::WallManipulator::IncrementSellCountForStyleInline(int style)
{
    bool found = false;
    for (int i = 0; i < (int)mSold.size(); i++) {
        if (mSold.mpBegin[i].mStyle == style) {
            mSold.mpBegin[i].mCount++;
            found = true;
            break;
        }
    }
    if (!found) {
        FenceSellCount sold;
        sold.mStyle = style;
        sold.mCount = 1;
        mSold.push_back(sold);
    }
}

// How many walls the line would replace, which fade out for the preview; their styles go on the
// sold list. -1 when a section can't be built or the family can't pay for them all.
int InteractorModule::WallManipulator::CheckForAffectedWalls(const EVec3 &start, const EVec3 &end)
{
    CTilePt startTile;
    CTilePt endTile;
    ConvertVertsToTiles(start, end, startTile, endTile);
    int direction = CTilePt::GetTileDirection(startTile, endTile);
    if (direction == 8)
        return 0;
    int segment = TileWalls::DirToWallSeg(direction);
    cFixedWorld *world = GetFixedWorld();
    TileWalls walls;
    EVec3 pos(start);
    EVec3 next(pos);
    GetAdjacentTileCoordinates(direction, 1, next);
    CTilePt tile(startTile);
    CTilePt nextTile(tile + CTilePt::sDirections[direction]);
    int affected = 0;
    if (world->OutOfBuildingBounds(tile, false))
        return -1;
    ERoom *room = 0;
    if (_globals.mHouse)
        room = _globals.mHouse->mWalls;
    CTilePt adjacent;
    while (!world->OutOfBuildingBounds(tile, false) && tile != endTile) {
        if (EIWallPart::isDiagonal(segment)) {
            for (int i = 0; i < 4; i++) {
                CTilePt beside(tile + CTilePt::sDirections[i]);
                if (world->OutOfBuildingBounds(beside, false) || (world->GetFlags(beside) & 0x10)) {
                    mItemCount = 0;
                    affected = -1;
                    break;
                }
            }
        }
        if (!LegalWallTile(tile, segment)) {
            affected = -1;
            mItemCount = 0;
            break;
        }
        if (!DoesNotConflictWithExistingArchitecture(tile, segment)) {
            affected = -1;
            mItemCount = 0;
            break;
        }
        mItemCount++;
        walls = world->GetWall(tile);
        if (walls.HasWall(segment)) {
            IncrementSellCountForStyleInline(walls.GetStyle(segment));
            if (room) {
                EIWallPart *part = room->GetWallFromTileAndSegment(segment, tile);
                if (part)
                    part->SetForceFadeOff(true);
                adjacent = tile;
                TileWalls::GetAdjacentTile(segment, &adjacent);
                part = room->GetWallFromTileAndSegment(TileWalls::GetOppositeSegment(segment), adjacent);
                if (part)
                    part->SetForceFadeOff(true);
            }
            affected++;
        }
        tile = nextTile;
        nextTile += CTilePt::sDirections[direction];
        nextTile.mLevel = 1;
        pos = next;
        GetAdjacentTileCoordinates(direction, 1, next);
    }
    if (affected == 0 && mItemCount > 0 && mAvailable != -1 && mItemCount > mAvailable)
        affected = -1;
    return affected;
}
