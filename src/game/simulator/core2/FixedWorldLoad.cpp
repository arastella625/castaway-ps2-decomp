// The game calls CTilePt's constructor and destructor here, where core's files inline them.
#define CTILEPT_DECLARE_ONLY
#include "game/simulator/core/FixedWorld.h"

#include "common/EGlobal.h"
#include "common/EVec2.h"
#include "game/EHouse.h"
#include "game/level/BitArray2D.h"
#include "game/level/ERLevel.h"
#include "game/simulator/core/InfluenceMap.h"
#include "game/simulator/core/_c2DArray.h"
#include "game/simulator/core2/PassiveInfluenceMap.h"

extern const s16 kFlagLayrerRsrcID;
extern const s16 kExtFloorRsrcID;
extern const s16 kExtWallRsrcID;

// Wii: cArray<u16>, whose constructor this inlines (FixedWorldSetSize.cpp has the same).
class ShortArray : public _c2DArray {
public:
    ShortArray(int xSize, int ySize) : _c2DArray(2, xSize, ySize, BString("")) {}
};

// The floors, walls and flags of a lot. Where the level came with maps of its own they replace the flags,
// and are deleted. A lot of another size gets new grids for the rooms and the influence.
int cFixedWorld::Load(iResFile *file, int)
{
    int error = ((_c2DArray *)mFloors)->ReadFromDisk(file, 0x41727279, kExtFloorRsrcID, 0);
    if (error)
        return error;
    error = ((_c2DArray *)mWalls)->ReadFromDisk(file, 0x41727279, kExtWallRsrcID, 0);
    if (error)
        return error;
    error = ((_c2DArray *)mFlags)->ReadFromDisk(file, 0x41727279, kFlagLayrerRsrcID, 0);
    if (error)
        return error;
    int xSize = mFloors->GetXSize();
    int ySize = mFloors->GetYSize();
    ERLevel *level = _globals.mHouse->mLevel;
    if (level && level->mBuildableTiles && level->mClearTiles && level->mFlag80Tiles) {
        bool hasClear = false;
        if (level->mClearTiles->GetXSize() && level->mClearTiles->GetYSize())
            hasClear = true;
        const BitArray2D *buildable = level->mBuildableTiles;
        ((WallPostStorage *)level->mWallPosts)->mX = buildable->mX;
        ((WallPostStorage *)level->mWallPosts)->mWidth = buildable->mWidth;
        ((WallPostStorage *)level->mWallPosts)->mY = buildable->mY;
        ((WallPostStorage *)level->mWallPosts)->mHeight = buildable->mHeight;
        for (u8 x = 0; x < xSize; x++) {
            for (u8 y = 0; y < ySize; y++) {
                CTilePt tile(x, y, 0);
                u8 flags = mFlags->Get(tile);
                if (!hasClear) {
                    flags &= ~0x30;
                } else {
                    flags |= 0x30;
                    if (level->mClearTiles->Get(y, x))
                        flags &= ~0x30;
                }
                flags &= ~1;
                if (level->mBuildableTiles->Get(y, x))
                    flags |= 1;
                flags &= ~0x80;
                if (level->mFlag80Tiles->Get(y, x))
                    flags |= 0x80;
                (*(cArray<u8> *)mFlags)(tile) = flags;
            }
        }
        delete level->mBuildableTiles;
        level->mBuildableTiles = 0;
        delete level->mClearTiles;
        level->mClearTiles = 0;
        delete level->mFlag80Tiles;
        level->mFlag80Tiles = 0;
    }
    if (xSize != mXSize || ySize != mYSize) {
        delete (_c2DArray *)mRooms;
        mRooms = (cArray<u16> *)new ShortArray(xSize, ySize);
        delete mInfluenceMap;
        mInfluenceMap = new InfluenceMap(xSize, ySize);
        delete mPassiveInfluenceMap;
        mPassiveInfluenceMap = new PassiveInfluenceMap(xSize, ySize);
        mXSize = xSize;
        mYSize = ySize;
    }
    CollisionMap::ResetCollisionMap();
    return 0;
}
