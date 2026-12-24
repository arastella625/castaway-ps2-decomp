#include "common/EGlobal.h"
#include "game/animation/SAnimator2.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/_c2DArray.h"

// The wall and floor tools keep the grid as it was before an edit. An undo swaps the two, so
// that a second one brings the edit back.

inline cFixedWorld::cFixedWorld(int xSize, int ySize)
{
    mXSize = 0;
    mYSize = 0;
    mFloors = 0;
    mRooms = 0;
    mFlags = 0;
    mInfluenceMap = 0;
    mPassiveInfluenceMap = 0;
    mWalls = 0;
    mWallUndo = 0;
    mFloorUndo = 0;
    SetSize(xSize, ySize, false);
    TileWalls::GenerateRotationLookups();
}

// Wii: CommitWallChanges. The Wii keeps GetHouse and SetWallArrayDirty as calls.
inline void cFixedWorld::CommitWallChangesInline()
{
    ComputeRooms(0);
    _globals.RecalcHouse();
    GetHouse()->ComputeAndStoreLotData();
    SAnimator2::SetWallArrayDirty();
}

void cFixedWorld::CommitWallChanges() { CommitWallChangesInline(); }

void cFixedWorld::PrepareWallUndoBuffer(CWallArray *walls)
{
    if (mWallUndo == 0)
        mWallUndo = CreateWallUndoBuffer();
    if (walls)
        mWallUndo->CopyFrom(walls);
    else
        mWallUndo->CopyFrom((_c2DArray *)mWalls);
}

CWallArray *cFixedWorld::CreateWallUndoBuffer()
{
    CWallArray *walls = new CWallArray(mXSize, mYSize);
    if (walls == 0)
        return 0;
    walls->CopyFrom((_c2DArray *)mWalls);
    return walls;
}

void cFixedWorld::DestroyWallUndoBuffer(CWallArray *walls)
{
    if (walls == 0) {
        delete mWallUndo;
        mWallUndo = 0;
    } else {
        delete walls;
    }
}

void cFixedWorld::UndoWallChanges()
{
    if (mWallUndo) {
        CWallArray walls(mXSize, mYSize);
        walls.CopyFrom((_c2DArray *)mWalls);
        ((_c2DArray *)mWalls)->CopyFrom(mWallUndo);
        CommitWallChangesInline();
        mWallUndo->CopyFrom(&walls);
    }
}

void cFixedWorld::PrepareFloorUndoBuffer()
{
    if (mFloorUndo == 0)
        mFloorUndo = new CFloorArray(mXSize, mYSize);
    mFloorUndo->CopyFrom((_c2DArray *)mFloors);
}

void cFixedWorld::CommitFloorChanges()
{
    GetFixedWorld()->ComputeRooms(0);
    _globals.RecalcHouse();
    GetHouse()->ComputeAndStoreLotData();
}

void cFixedWorld::UndoFloorChanges()
{
    CFloorArray floors(mXSize, mYSize);
    floors.CopyFrom((_c2DArray *)mFloors);
    if (mFloorUndo) {
        ((_c2DArray *)mFloors)->CopyFrom(mFloorUndo);
        mFloorUndo->CopyFrom(&floors);
    }
}

void cFixedWorld::DestroyFloorUndoBuffer()
{
    delete mFloorUndo;
    mFloorUndo = 0;
}

void cFixedWorld::CreateTheWorld() { gFixedWorld = new cFixedWorld(0x27, 0x27); }

void cFixedWorld::DestroyTheWorld()
{
    delete gFixedWorld;
    gFixedWorld = 0;
}
