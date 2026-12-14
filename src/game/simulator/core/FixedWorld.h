#ifndef GAME_SIMULATOR_CORE_FIXEDWORLD_H
#define GAME_SIMULATOR_CORE_FIXEDWORLD_H

#include "common/types.h"
#include "game/simulator/core/cXObject.h"

// A whole tile: x, y, level. Built from numbers, it turns anything that doesn't fit in a byte to 0.
class CTilePt {
public:
    s8 mX;     // 0x00
    s8 mY;     // 0x01
    s8 mLevel; // 0x02

    CTilePt() { mLevel = 0; }
    CTilePt(const CTilePt &other)
    {
        mX = other.mX;
        mY = other.mY;
        mLevel = other.mLevel;
    }
    CTilePt(int x, int y, int level)
    {
        mX = x;
        mY = y;
        if (mX != x)
            mX = 0;
        if (mY != y)
            mY = 0;
        mLevel = level;
    }
    // Wii: CTilePt(const FTilePt &, int), which doesn't check.
    CTilePt(const cXObject *object, int level)
    {
        mX = object->mTileX >> 4;
        mY = object->mTileY >> 4;
        mLevel = level;
    }
    // The same from a PlacementSpec's tile. Through the spec pointer, GCC folds the tile's
    // offset into each load (TestPlace); bound to spec->mTile, the reference becomes a
    // register that GCSE keeps for the whole function.
    CTilePt(const PlacementSpec *spec, int level)
    {
        mX = spec->mTile.mX >> 4;
        mY = spec->mTile.mY >> 4;
        mLevel = level;
    }
    CTilePt(const FTilePt &tile, int level)
    {
        mX = tile.mX >> 4;
        mY = tile.mY >> 4;
        mLevel = level;
    }
    ~CTilePt() {}
    CTilePt &operator=(const CTilePt &other)
    {
        mX = other.mX;
        mY = other.mY;
        mLevel = other.mLevel;
        return *this;
    }
    CTilePt &operator+=(const CTilePt &other)
    {
        mX += other.mX;
        mY += other.mY;
        return *this;
    }
    CTilePt operator-(const CTilePt &other) const { return CTilePt(mX - other.mX, mY - other.mY, mLevel); }
    void Set(int x, int y)
    {
        mX = x;
        mY = y;
    }
    void Set(int x, int y, int level)
    {
        mX = x;
        mY = y;
        mLevel = level;
    }
    int GetX() const { return mX; }
    int GetY() const { return mY; }
    // Wii: SetX and SetY store the int and return the stored byte, sign-extended. The
    // return is what UpdateChairFacing needs: unused there, it still leaves the shift that
    // the bounds check's read of the byte reuses two blocks later.
    int SetX(int x) { return mX = x; }
    int SetY(int y) { return mY = y; }
    int GetLevel() const { return mLevel; }
    // Wii: ToFTilePt, the tile's centre: each coordinate through SetInteger, then SetFrac(8).
    FTilePt ToFTilePt() const
    {
        FTilePt tile;
        FTilePt::SetInteger(&tile.mX, mX);
        FTilePt::SetFrac(&tile.mX, 8);
        FTilePt::SetInteger(&tile.mY, mY);
        FTilePt::SetFrac(&tile.mY, 8);
        return tile;
    }
    // The same, called as functions (0x248DB8, 0x248DC0) where they aren't inlined.
    int GetXOutOfLine() const;
    int GetYOutOfLine() const;
};

// GenericSimCall 0x3A: one tile's walls, 0x40 bytes, with an out-of-line destructor. A segment
// is one side of the tile.
class TileWalls {
public:
    u32 mSegments;        // 0x00  one bit per segment that has a wall or fence; 0x30 the diagonals
    u32 pad_0x4[0xf];     // 0x04  styles from +8, a u16 per segment index (Wii GetStyle)

    // Wii core2; these bodies are in core2/TileWallsCore2.cpp and its neighbours. The
    // constructors and assignment move 0x38 bytes (the Wii's 0x2C).
    TileWalls();                                          // 0x1E2AC0
    TileWalls(const TileWalls &other);                    // 0x1E2AF0
    TileWalls &operator=(const TileWalls &other);         // 0x1E2B48
    // Wii: IsSingleWall, one segment bit no higher than 0x20. PS2 inlines it in the functions
    // that assert it, where only its loop survives.
    static int IsSingleWall(int segment);                 // 0x1E2A70
    static int IsSingleWallInline(int segment)
    {
        int count = 0;
        for (int bits = segment; bits; bits &= bits - 1)
            count++;
        if (count == 1 && segment <= 0x20)
            return 1;
        return 0;
    }
    int CanAdd(int segment) const;                        // 0x1C1E78
    void RemoveWall(int segment);                         // 0x1E2F80
    void RemoveAllWalls();                                // 0x1E2FC0
    int First() const;                                    // 0x1E2FC8
    int Next(int segment) const;                          // 0x1E3030
    // Wii: Get/SetFloorValue(DiagonalSideSelector): sides 1 and 2 use the first style word,
    // the rest the one at 0x14.
    int GetFloorValue(int side) const;                    // 0x1E3090
    int SetFloorValue(int floor, int side);               // 0x1E30B0
    static int DirToWallSeg(int dir);                     // 0x1E2948
    static int GetWallBetween(int dir);                   // 0x1E2998
    static int GetOppositeSegment(int segment);           // 0x1E28E8
    ~TileWalls();                                         // 0x1E2B20
    int HasWall(int segment) const;                       // 0x1E2B78
    int HasWall() const;                                  // 0x1E2B90  any segment
    // Wii: HasWallNotFence and HasFenceNotWall, with IsFenceStyle inlined.
    bool HasWallNotFence(int segment) const;              // 0x1E2BA0
    bool HasFenceNotWall(int segment) const;              // 0x1E2C08
    // Wii: GetStyle(TileWallsSegment), a WallStyle.
    int GetStyle(int segment) const;                      // 0x1E2E40
    // Wii: HasDiagonal, bits 0x30 of the first word.
    int HasDiagonal() const;                              // 0x1E2C70
    void Rotate(int quarterTurns);                        // 0x1C1B50
    // Wii: RotateSegment(TileWallsSegment, int), one segment turned by quarter turns.
    static int RotateSegment(int segment, int quarterTurns); // 0x1E30E0
    // Both return the segment.
    int AddWall(int segment);                             // 0x1E2EF0
    int SetStyle(int style, int segment);                 // 0x1E2EB8
    void SetPattern(int pattern, int segment, int side);  // 0x1E2D60
    static int GetWallSegsBetweenTiles(CTilePt *a, CTilePt *b, int &segmentA, int &segmentB); // 0x1C1F98
};

class ERoom {
public:
    static void DeleteWallAtTile(const CTilePt &tile, TileWalls &walls, int segment); // 0x31F8C8
};

// The tile flag grid: row pointers by x, a byte for each y.
struct TileFlagGrid {
    u8 pad_0x0[0xc];
    u8 **mRows; // 0x0c

    // The byte for a tile. A member of the grid, not the world: CalcArmorAgainstDamage's
    // inlined copy loads the grid pointer before the two index calls and keeps it across
    // them, the inline's copy of this.
    u8 Get(const CTilePt &tile) const { return mRows[tile.GetXOutOfLine()][tile.GetYOutOfLine()]; }
};

// Wii: cArray<T> over _c2DArray, one T per tile, indexed by CTilePt. TileFlagGrid above is
// the same layout for the flags; matched code depends on it, so it stays.
template <class T> struct cArray {
    u32 pad_0x0;
    int mYSize;  // 0x04  Wii: _c2DArray::GetYSize (cFixedWorld::GetRoom reads it)
    int mXSize;  // 0x08  Wii: _c2DArray::GetXSize
    T **mRows;   // 0x0c  by x, then y

    int GetXSize() const { return mXSize; }
    int GetYSize() const { return mYSize; }
    // Wii: operator()(const CTilePt &). Through GetX and GetY out of line, as every PS2 copy has.
    T &operator()(const CTilePt &tile) { return mRows[tile.GetXOutOfLine()][tile.GetYOutOfLine()]; }
};

// Wii: TileWallStorage, 8 bytes per tile. Only the first byte is known: HasWalls tests it.
struct TileWallStorage {
    u8 mWalls;      // 0x00
    u8 pad_0x1[7];
};

// Wii: FloorPattern, the floor on a tile. An int-sized enum: SetFloor compares and stores
// the parameter without masking it.
enum FloorPattern { kFloorNone = 0 };

class cFixedWorld {
public:
    u8 pad_0x0[0x10];
    int mXSize;           // 0x10  GetXSize
    int mYSize;           // 0x14  GetYSize
    cArray<u8> *mFloors;  // 0x18  Wii: GetFloor, SetFloor
    cArray<u16> *mRooms;  // 0x1c  Wii: GetRoom, SetRoom; null before the rooms are built
    TileFlagGrid *mFlags; // 0x20
    cArray<TileWallStorage> *mWalls; // 0x24  Wii: HasWalls, GetWallStorage

    void DeleteArrays();                                       // 0x1C4CB8
    void SetSize(int x, int y, bool clear);                    // 0x1C4790
    int GetMaxSize() const;                                    // 0x1E4388  always 0x40
    FloorPattern SetFloor(const CTilePt &tile, FloorPattern floor); // 0x1E4480  returns the old one
    void SetRoom(const CTilePt &tile, u16 room);               // 0x1E4610
    int HasWalls(const CTilePt &tile);                         // 0x1E46F0
    TileWallStorage *GetWallStorage(const CTilePt &tile);      // 0x1E4758

    void UpdateRoomStyles(); // 0x1C96A0  Wii's name
    int OutOfGrid(const CTilePt &tile) const;
    // Wii keeps it as a function; PS2 inlines it in UserCanPlace. The edge row and column
    // of the grid count as out of bounds here.
    // One if with ||: written as four ifs, the last is if-converted to movn.
    int OutOfBounds(const CTilePt &tile) const
    {
        if (tile.mX < 1 || tile.mX >= mXSize - 1 || tile.mY < 1 || tile.mY >= mYSize - 1)
            return 1;
        return 0;
    }
    TileWalls GetWall(const CTilePt &tile);              // 0x1C5470
    void SetWall(const CTilePt &tile, TileWalls walls);  // 0x1C5910
    void CommitWallChanges();                            // 0x1E4998
    int GetXSize() const; // 0x1E4378, +0x10
    int GetYSize() const; // 0x1E4380, +0x14
    // Wii: GetRoom, the room a tile is in.
    u16 GetRoom(const CTilePt &tile); // 0x1E4540
    // Wii: IsGrassAt and IsOutside.
    int IsGrassAt(const CTilePt &tile); // 0x1C9560
    int IsOutside(const CTilePt &tile); // 0x1E4680
    int MayEditTile(const CTilePt &tile) const; // 0x1E47C0  Wii's name; PS2 by cXObject::UserCanPickup
    // Wii: GetFlags and SetFlags, inlined in GenericSimCall 0x33.
    // Unsigned: TestPlace tests the bits after an lbu.
    u8 GetFlags(const CTilePt &tile) const { return mFlags->Get(tile); }
    // Wii: HasRoof, bit 3 of the tile's flags. Inlined into CalcArmorAgainstDamage.
    int HasRoof(const CTilePt &tile) const { return ((u8)GetFlags(tile) >> 3) & 1; }
    void SetFlags(const CTilePt &tile, s8 flags) { mFlags->mRows[tile.GetXOutOfLine()][tile.GetYOutOfLine()] = flags; }
    // Wii's name; WallManipulator::OnStop calls it with no walls.
    void DestroyWallUndoBuffer(class CWallArray *walls); // 0x1E4948
    void DestroyFloorUndoBuffer(); // 0x1E4C38  Wii's name; FloorPainter::OnStop calls it
};
extern cFixedWorld *gFixedWorld;
// Wii: CheckWallFlags, whether the walls at a tile suit an object's facing and wall flags.
int CheckWallFlags(const FTilePt &tile, int level, int facing, int flags); // 0x1C3CC8
// Wii: GetFixedWorld, a function. On PS2 the inline's return-value copy is what orders the
// loads of UserCanPlace's second CTilePt (x in v1, y in v0); reading gFixedWorld directly
// swaps them. UserCanPickup matched either way.
inline cFixedWorld *GetFixedWorld() { return gFixedWorld; }

// Set by the user-placement checks: the reason the last one failed (UserCanPickup's codes
// are 0x25 to 0x27, UserCanPlace's 1 and 0xB) and the object that was in the way.
extern int gPlacementError;           // 0x492824
extern cXObject *gPlacementConflict;  // 0x492828

#endif
