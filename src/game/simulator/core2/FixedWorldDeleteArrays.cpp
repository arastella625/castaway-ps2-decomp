#include "game/simulator/core/FixedWorld.h"

#include "game/simulator/core/InfluenceMap.h"
#include "game/simulator/core/_c2DArray.h"
#include "game/simulator/core2/PassiveInfluenceMap.h"

// 0x1C4CB8. The grids are _c2DArrays, of which cArray and TileFlagGrid show only the fields.
void cFixedWorld::DeleteArrays()
{
    delete (_c2DArray *)mFloors;
    mFloors = 0;
    delete (_c2DArray *)mWalls;
    mWalls = 0;
    delete (_c2DArray *)mRooms;
    mRooms = 0;
    delete (_c2DArray *)mFlags;
    mFlags = 0;
    delete mInfluenceMap;
    mInfluenceMap = 0;
    delete mPassiveInfluenceMap;
    mPassiveInfluenceMap = 0;
    delete (_c2DArray *)mWallUndo;
    mWallUndo = 0;
    delete (_c2DArray *)mFloorUndo;
    mFloorUndo = 0;
}
