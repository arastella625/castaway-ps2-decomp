#ifndef GAME_SIMULATOR_CORE_FIXEDWORLD_H
#define GAME_SIMULATOR_CORE_FIXEDWORLD_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Commander.h"
#include "game/simulator/core/cXObject.h"

#include "game/simulator/core/CTilePt.h"

// CTilePt's members with no out-of-line copy in the game (CTilePt.h says why they're here).
inline CTilePt::CTilePt(const cXObject *object, int level)
{
    mX = object->mTileX >> 4;
    mY = object->mTileY >> 4;
    mLevel = level;
}
// The same from a PlacementSpec's tile. Through the spec pointer, GCC folds the tile's
// offset into each load (TestPlace); bound to spec->mTile, the reference becomes a
// register that GCSE keeps for the whole function.
inline CTilePt::CTilePt(const PlacementSpec *spec, int level)
{
    mX = spec->mTile.mX >> 4;
    mY = spec->mTile.mY >> 4;
    mLevel = level;
}
inline CTilePt CTilePt::operator-(const CTilePt &other) const
{
    return CTilePt(mX - other.mX, mY - other.mY, mLevel);
}
inline int CTilePt::GetX() const { return mX; }
inline int CTilePt::GetY() const { return mY; }
inline int CTilePt::GetLevel() const { return mLevel; }

// GenericSimCall 0x3A: one tile's walls, 0x40 bytes, with an out-of-line destructor. A segment
// is one side of the tile.
class TileWalls {
public:
    u32 mSegments;        // 0x00  one bit per segment that has a wall or fence; 0x30 the diagonals
    int mPlacements;      // 0x04  two bits per straight segment (Wii: GetPlacement)
    u16 mStyles[6];       // 0x08  by segment index (Wii: GetStyle)
    u16 mPatterns[8];     // 0x14  by segment index and side (Wii: SetPattern)
    // Names ours, from CanAdd.
    int mRotation;        // 0x24  quarter turns; Wii too
    bool mBlocked8;       // 0x28  the sides no wall can go on, by segment bit
    bool mBlocked4;       // 0x2c
    bool mBlocked1;       // 0x30
    bool mBlocked2;       // 0x34
    u32 pad_0x38[2];      // 0x38

    // Wii's constructor, inline in GetWall. The flags are what blocks each side.
    TileWalls(const struct TileWallStorage &storage, bool blocked1, bool blocked2, bool blocked8, bool blocked4);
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
    // Wii's name: fills the tables Rotate and RotateDiagonal read.
    static void GenerateRotationLookups();                // 0x1C1928
    static int SegmentToIndexOutOfLine(int segment, int side); // 0x1E29F8  the game's copy, by a second name
    // Wii: GetPlacement and SetPlacement (TileWalls::SheerPlacement, TileWallsSegment), inlined on
    // PS2 (Rotate). The two calls whose results go unused are what is left of their asserts.
    int GetPlacement(int segment) const
    {
        HasWall(segment);
        IsSingleWall(segment);
        int index = SegmentToIndexOutOfLine(segment, 0);
        if (index >= 4)
            return 3;
        index *= 2;
        return (mPlacements & (3 << index)) >> index;
    }
    void SetPlacement(int placement, int segment)
    {
        HasWall(segment);
        IsSingleWall(segment);
        int index = SegmentToIndexOutOfLine(segment, 0);
        if (index < 4)
            mPlacements = (mPlacements & ~(3 << index * 2)) | (placement << index * 2);
    }
    int CanAdd(int segment) const;                        // 0x1C1E78
    void RemoveWall(int segment);                         // 0x1E2F80
    void RemoveAllWalls();                                // 0x1E2FC0
    int First() const;                                    // 0x1E2FC8
    // Wii: DiagonalSideSelector, an int-sized enum.
    enum DiagonalSideSelector { kDiagonalNone = 0 };
    // Wii's names. The table is bss: filled in at run time, five sides per rotation.
    static int sRotateDiagonalLookup[][5];                // 0x5B8548
    static int sRotateSegmentLookup[][0x40];              // 0x5B8148
    static int RotateDiagonal(DiagonalSideSelector side, int rotation); // 0x1E3100
    int Next(int segment) const;                          // 0x1E3030
    // Wii: Get/SetFloorValue(DiagonalSideSelector): sides 1 and 2 use the first style word,
    // the rest the one at 0x14.
    int GetFloorValue(int side) const;                    // 0x1E3090
    int SetFloorValue(int floor, int side);               // 0x1E30B0
    static int DirToWallSeg(int dir);                     // 0x1E2948
    static int GetWallBetween(int dir);                   // 0x1E2998
    static int GetOppositeSegment(int segment);           // 0x1E28E8
    // Wii's name: moves the tile to the one across the segment.
    static void GetAdjacentTile(int segment, CTilePt *tile); // 0x1E2830  Wii's name: moves the tile across it
    ~TileWalls();                                         // 0x1E2B20
    int HasWall(int segment) const;                       // 0x1E2B78
    int HasWall() const;                                  // 0x1E2B90  any segment
    // Wii: HasWallNotFence and HasFenceNotWall, with IsFenceStyle inlined.
    bool HasWallNotFence(int segment) const;              // 0x1E2BA0
    bool HasFenceNotWall(int segment) const;              // 0x1E2C08
    // Wii: GetStyle(TileWallsSegment), a WallStyle.
    int GetStyle(int segment) const;                      // 0x1E2E40
    // Wii: GetPattern(TileWallsSegment, DiagonalSideSelector), a WallPattern.
    int GetPattern(int segment, int side) const;          // 0x1E2C90
    // Wii: SegmentToIndex(TileWallsSegment, DiagonalSideSelector), inlined on PS2.
    static int SegmentToIndex(int segment, int side)
    {
        int index = 0;
        for (int bits = 0xff; !(segment & 1) && bits; bits >>= 1) {
            segment >>= 1;
            index++;
        }
        switch (side) {
        case 0:
        case 2:
            break;
        case 1:
        case 4:
            index++;
            break;
        case 3:
            index += 2;
            break;
        }
        return index;
    }
    // Wii: HasDiagonal, bits 0x30 of the first word.
    int HasDiagonal() const;                              // 0x1E2C70
    void Rotate(int quarterTurns);                        // 0x1C1B50
    // Wii: RotateSegment(TileWallsSegment, int), one segment turned by quarter turns.
    static int RotateSegment(int segment, int quarterTurns); // 0x1E30E0
    // Both return the segment.
    int AddWall(int segment);                             // 0x1E2EF0
    int SetStyle(int style, int segment);                 // 0x1E2EB8
    int SetPattern(int pattern, int segment, int side);  // 0x1E2D60
    // Wii's name: moves the tile one step over a segment, but not over a diagonal.
    static int GetWallSegsBetweenTiles(CTilePt *a, CTilePt *b, int &segmentA, int &segmentB); // 0x1C1F98
};

#include "game/ERoom.h"

// The game has these as functions (TileWallsCore2.cpp) and inlines them in cFixedWorld's code.
// A file that needs them inline asks for it.
#ifdef TILEWALLS_INLINE
inline TileWalls::TileWalls() { memset(this, 0, 0x38); }
inline TileWalls::TileWalls(const TileWalls &other)
{
    void *to = this;
    const void *from = &other;
    memcpy(to, from, 0x38);
}
inline TileWalls::~TileWalls() {}
// Wii: IndexToSegment(int, DiagonalSideSelector *).
inline int IndexToSegmentInline(int index, int *side)
{
    if (side)
        *side = 0;
    return 1 << index;
}
inline int TileWalls::SetStyle(int style, int segment)
{
    for (u32 i = 0; i < 6; i++) {
        if (IndexToSegmentInline(i, 0) & segment)
            mStyles[i] = style;
    }
    return segment;
}
#endif

// The tile flag grid: row pointers by x, a byte for each y.
struct TileFlagGrid {
    u8 pad_0x0[0xc];
    u8 **mRows; // 0x0c

    // The byte for a tile. A member of the grid, not the world: CalcArmorAgainstDamage's
    // inlined copy loads the grid pointer before the two index calls and keeps it across
    // them, the inline's copy of this.
    u8 Get(const CTilePt &tile) const { return mRows[tile.GetXOutOfLine()][tile.GetYOutOfLine()]; }
};

// Wii: TileWallStorage, a tile's walls packed into 8 bytes. Field names ours.
struct TileWallStorage {
    u8 mWalls;       // 0x00  TileWalls::mSegments
    u8 mPlacements;  // 0x01
    u8 mStyles[2];   // 0x02
    u8 mPatterns[4]; // 0x04

    // Wii's names.
    bool HasDiagonal() const { return (mWalls & 0x30) != 0; }
    void Clear() { memset(this, 0, sizeof(*this)); }
};

// Wii: cArrayRow<T>, what cArray<T>::operator[] returns. The copy constructor is what makes the
// compiler keep each one on the stack (cFixedWorld::SetSize and GetWall).
template <class T> struct cArrayRow {
    T *mRow; // 0x00

    cArrayRow(T *row) : mRow(row) {}
    cArrayRow(const cArrayRow &other) : mRow(other.mRow) {}
    ~cArrayRow() {}
    T &operator[](int y) { return mRow[y]; }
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
    cArrayRow<T> operator[](int x) const { return cArrayRow<T>(mRows[x]); }
    T &operator()(const CTilePt &tile) { return mRows[tile.GetXOutOfLine()][tile.GetYOutOfLine()]; }
};

// Wii: FloorPattern, the floor on a tile. An int-sized enum: SetFloor compares and stores
// the parameter without masking it.
enum FloorPattern { kFloorNone = 0 };

// A Commander: the destructor stores vtable 0x4B74D0 over Commander's, at 0x0c, and ends in
// ~Commander. The vtable has the destructor and DoCommand. The interface pragma keeps it
// external, so the rebuild links the game's.
class cFixedWorld : public Commander {
public:
    int mXSize;           // 0x10  GetXSize
    int mYSize;           // 0x14  GetYSize
    cArray<u8> *mFloors;  // 0x18  Wii: GetFloor, SetFloor
    cArray<u16> *mRooms;  // 0x1c  Wii: GetRoom, SetRoom; null before the rooms are built
    TileFlagGrid *mFlags; // 0x20
    cArray<TileWallStorage> *mWalls; // 0x24  Wii: HasWalls, GetWallStorage
    class InfluenceMap *mInfluenceMap; // 0x28  Wii: GetInfluenceMap
    class PassiveInfluenceMap *mPassiveInfluenceMap; // 0x2c
    class CWallArray *mWallUndo;     // 0x30  the walls before an edit; null outside one
    class CFloorArray *mFloorUndo;   // 0x34  the same for the floors

    // Wii keeps the constructor; PS2 inlines it in CreateTheWorld. Its size is 0x38 bytes.
    inline cFixedWorld(int xSize, int ySize);

    virtual ~cFixedWorld();                                    // 0x1E4160
    // Two commands: 0x86 recomputes the rooms, 0x98 moves the world by a packed tile offset.
    virtual int DoCommand(s16 command, int arg);               // 0x1E4248
    // Wii: Save, the floors, walls and flags as 'Arry' resources. The version is not used.
    int Save(class iResFile *file, int version);               // 0x1E41A8
    void OffsetWorld(const CTilePt &offset);                   // 0x1C8420  Wii's name
    void DeleteArrays();                                       // 0x1C4CB8
    void ComputeRooms(int a);                                  // 0x1C64E8
    // Wii's name. With keep, what fits of the old grids is copied. 0 when the size won't do.
    int SetSize(int xSize, int ySize, bool keep);              // 0x1C4790
    static void CreateTheWorld();                              // 0x1E4C70
    static void DestroyTheWorld();                             // 0x1E4D00
    // Wii's name. 0, or the error reading one of the three grids.
    int Load(class iResFile *file, int version);               // 0x1C4E30
    int GetMaxSize() const;                                    // 0x1E4388  always 0x40
    inline void ClampToGrid(CTilePt &tile) const; // Wii's name; FixedWorldGetFloor.cpp
    FloorPattern GetFloor(const CTilePt &tile);                     // 0x1E4390  Wii's name
    FloorPattern SetFloor(const CTilePt &tile, FloorPattern floor); // 0x1E4480  returns the old one
    void SetRoom(const CTilePt &tile, u16 room);               // 0x1E4610
    int HasWalls(const CTilePt &tile);                         // 0x1E46F0
    TileWallStorage *GetWallStorage(const CTilePt &tile);      // 0x1E4758

    void UpdateRoomStyles(); // 0x1C96A0  Wii's name
    int OutOfGrid(const CTilePt &tile) const;
    // Wii's name. Two rows and columns in from each edge; the flag is unused.
    int OutOfBuildingBounds(const CTilePt &tile, bool a) const; // 0x1E42D8
    // Wii keeps it as a function; PS2 inlines it in UserCanPlace. The edge row and column
    // of the grid count as out of bounds here.
    // One if with ||: written as four ifs, the last is if-converted to movn.
    int OutOfBounds(const CTilePt &tile) const
    {
        if (tile.mX < 1 || tile.mX >= mXSize - 1 || tile.mY < 1 || tile.mY >= mYSize - 1)
            return 1;
        return 0;
    }
    // Wii's name: flag 1 and neither 0x20 nor 0x80.
    int IsBuildable(const CTilePt &tile) const
    {
        u8 flags = mFlags->Get(tile);
        int buildable = 0;
        if ((flags & 1) && !(flags & 0x20) && !(flags & 0x80))
            buildable = 1;
        return buildable;
    }
    TileWalls GetWall(const CTilePt &tile);              // 0x1C5470
    void SetWall(const CTilePt &tile, TileWalls walls);  // 0x1C5910
    void CommitWallChanges();                            // 0x1E4998
    inline void CommitWallChangesInline();               // UndoWallChanges has it inlined
    int GetXSize() const; // 0x1E4378, +0x10
    int GetYSize() const; // 0x1E4380, +0x14
    int ComputeArchValue(bool *other); // 0x1E4238  Wii's name: always 0 and false
    // Wii: GetRoom, the room a tile is in.
    u16 GetRoom(const CTilePt &tile); // 0x1E4540
    // The same body for XRoute::EvalTileForGoal, which has it inline.
    u16 GetRoomInline(const CTilePt &tile)
    {
        if (!mRooms)
            return 0;
        if (tile.GetXOutOfLine() < 0 || tile.GetXOutOfLine() >= mRooms->GetXSize()
            || tile.GetYOutOfLine() < 0 || tile.GetYOutOfLine() >= mRooms->GetYSize())
            return 0;
        return (*mRooms)(tile);
    }
    int GetRoomIdFromPoint(CTilePt &tile); // 0x1CA1C8  Wii's name
    // Wii: IsGrassAt and IsOutside.
    int IsGrassAt(const CTilePt &tile); // 0x1C9560
    int ResolveRoomID(const FTilePt &tile, int a); // 0x1CA2F8  Wii's name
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
    class CWallArray *CreateWallUndoBuffer();            // 0x1E48B0
    void PrepareWallUndoBuffer(class CWallArray *walls); // 0x1E4848  Wii's names, both
    void UndoWallChanges();        // 0x1E49D8
    void PrepareFloorUndoBuffer(); // 0x1E4AB0  Wii's name
    void CommitFloorChanges();     // 0x1E4B50  Wii's names, both
    void UndoFloorChanges();       // 0x1E4B90
    void DestroyFloorUndoBuffer(); // 0x1E4C38  Wii's name; FloorPainter::OnStop calls it
};
extern cFixedWorld *gFixedWorld;
// Wii's names (the Wii's spelling too): the resource IDs cFixedWorld::Save writes its grids under.
extern const s16 kFlagLayrerRsrcID; // 0x49244C
extern const s16 kExtFloorRsrcID;   // 0x49244E
extern const s16 kExtWallRsrcID;    // 0x492450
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
