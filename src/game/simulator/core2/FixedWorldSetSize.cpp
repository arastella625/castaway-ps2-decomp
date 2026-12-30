#include "game/simulator/core/FixedWorld.h"

#include "game/simulator/core/InfluenceMap.h"
#include "game/simulator/core/_c2DArray.h"
#include "game/simulator/core2/PassiveInfluenceMap.h"

// Wii: cArray<u8> and cArray<u16>, whose constructors this inlines. FixedWorld.h's cArray has the
// fields alone. Two classes, because a template would get a second copy of the empty string.
class ByteArray : public _c2DArray {
public:
    ByteArray(int xSize, int ySize) : _c2DArray(1, xSize, ySize, BString("")) {}
};
class ShortArray : public _c2DArray {
public:
    ShortArray(int xSize, int ySize) : _c2DArray(2, xSize, ySize, BString("")) {}
};

int cFixedWorld::SetSize(int xSize, int ySize, bool keep)
{
    if (mXSize == xSize && mYSize == ySize)
        return 1;
    if (xSize > GetMaxSize() || ySize > GetMaxSize() || xSize < 8 || ySize < 8)
        return 0;
    if (keep) {
        cArray<u8> *floors = (cArray<u8> *)new CFloorArray(xSize, ySize);
        cArray<u8> *flags = (cArray<u8> *)new ByteArray(xSize, ySize);
        cArray<TileWallStorage> *walls = (cArray<TileWallStorage> *)new CWallArray(xSize, ySize);
        int x, y;
        int keepX = mXSize < xSize ? mXSize : xSize;
        int keepY = mYSize < ySize ? mYSize : ySize;
        for (y = 0; y < keepY; y++) {
            for (x = 0; x < keepX; x++) {
                (*floors)[x][y] = (*mFloors)[x][y];
                (*flags)[x][y] = (*(cArray<u8> *)mFlags)[x][y];
                (*walls)[x][y] = (*mWalls)[x][y];
            }
        }
        // The walls on the far edges go.
        for (y = 0; y < keepY; y++) {
            (*walls)[keepX - 1][y].Clear();
            (*walls)[keepX - 2][y].mWalls &= ~4;
        }
        for (x = 0; x < keepX; x++) {
            (*walls)[x][keepY - 1].Clear();
            (*walls)[x][keepY - 2].mWalls &= ~8;
        }
        DeleteArrays();
        mFloors = floors;
        mFlags = (TileFlagGrid *)flags;
        mWalls = walls;
    } else {
        DeleteArrays();
        mFloors = (cArray<u8> *)new CFloorArray(xSize, ySize);
        mFlags = (TileFlagGrid *)new ByteArray(xSize, ySize);
        mWalls = (cArray<TileWallStorage> *)new CWallArray(xSize, ySize);
    }
    mRooms = (cArray<u16> *)new ShortArray(xSize, ySize);
    mInfluenceMap = new InfluenceMap(xSize, ySize);
    mPassiveInfluenceMap = new PassiveInfluenceMap(xSize, ySize);
    mXSize = xSize;
    mYSize = ySize;
    return 1;
}
