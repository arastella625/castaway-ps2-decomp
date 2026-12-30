#ifndef GAME_SIMULATOR_CORE_CTILEPT_H
#define GAME_SIMULATOR_CORE_CTILEPT_H

// The game has every member below twice: inlined where it's used, and once out of line in the
// block at 0x2489D0 to 0x248E58, in the Wii's order. That is GCC's out-of-line copy of an inline
// function, which goes to a linkonce section the tools don't read, so here the copies are plain
// definitions: CTilePt.cpp defines CTILEPT_OUT_OF_LINE, which takes `inline` off every body
// but operator+, and CTilePtPlus.cpp does the same for operator+ alone. operator+ needs its own
// file because the game's copy inlines CTilePt(int, int, int), which CTilePt.cpp makes a call.
// CTilePt(eCTilePtDir, int) calls operator= in the game: its body comes first, as here.
// The Wii's GetRow, GetColumn, operator-, GetLevel and GetTileDirection have no copy in that
// block; the ones the simulator uses are inline in FixedWorld.h.
#ifdef CTILEPT_OUT_OF_LINE
#define CTILEPT_INLINE
#else
#define CTILEPT_INLINE inline
#endif
#ifdef CTILEPT_OUT_OF_LINE_PLUS
#define CTILEPT_INLINE_PLUS
#else
#define CTILEPT_INLINE_PLUS inline
#endif

// A file where the game calls the copies defines CTILEPT_DECLARE_ONLY and gets no bodies
// (KFTTarget.cpp, whose hut placement copies and destroys one out of line).

#include "common/EVec3.h"
#include "common/types.h"
#include "game/simulator/core/cXObject.h"

// Wii: eCTilePtDir, an index into CTilePt::sDirections.
enum eCTilePtDir {
    kCTilePtDirNone = 0
};

// A whole tile: x, y, level. Built from numbers, it turns anything that doesn't fit in a byte to 0.
class CTilePt {
public:
    s8 mX;     // 0x00
    s8 mY;     // 0x01
    s8 mLevel; // 0x02

    // Wii: sDirections, twelve tiles (0x24 bytes of bss) that CTilePt(eCTilePtDir, int) copies.
    static CTilePt sDirections[];

    CTilePt(const EVec3 &v);
    EVec3 GetEVec3() const;
    // The same with x and y swapped.
    EVec3 GetEVec3M() const;
    f32 GetXf() const;
    f32 GetYf() const;
    CTilePt();
    CTilePt(const CTilePt &other);
    // Wii: CTilePt(const FTilePt &, int), which doesn't check.
    CTilePt(const FTilePt &tile, int level);
    CTilePt(int x, int y, int level);
    CTilePt(f32 x, f32 y, int level);
    CTilePt(eCTilePtDir dir, int level);
    ~CTilePt();
    CTilePt &operator=(const CTilePt &other);
    bool operator==(const CTilePt &other) const;
    bool operator!=(const CTilePt &other) const;
    bool operator<(const CTilePt &other) const;
    CTilePt &operator+=(const CTilePt &other);
    CTilePt &operator-=(const CTilePt &other);
    CTilePt operator+(const CTilePt &other) const;
    // Wii's name: an index into sDirections, or 8 for the same tile.
    static int GetTileDirection(const CTilePt &from, const CTilePt &to); // 0x1ED7E0
    // Wii: ToFTilePt, the tile's centre: each coordinate through SetInteger, then SetFrac(8).
    FTilePt ToFTilePt() const;
    // Wii: GetX and GetY. The game's copies (0x248DB8, 0x248DC0) are called from some files
    // and inlined in others, so the called ones have their own names here.
    int GetXOutOfLine() const;
    int GetYOutOfLine() const;
    void Get(int *x, int *y) const;
    // Wii: SetX and SetY store the int and return the stored byte, sign-extended. The
    // return is what UpdateChairFacing needs: unused there, it still leaves the shift that
    // the bounds check's read of the byte reuses two blocks later.
    int SetX(int x);
    int SetY(int y);
    void Set(int x, int y);
    void Set(int x, int y, int level);
    void Set(f32 x, f32 y, int level);
    void SetLevel(int level);

    // Wii's name: which of the eight neighbours `to` is of `from`, 8 for none.

    // Inline in FixedWorld.h, with no copy in the game's block.
    CTilePt(const cXObject *object, int level);
    CTilePt(const PlacementSpec *spec, int level);
    CTilePt operator-(const CTilePt &other) const;
    int GetX() const;
    int GetY() const;
    int GetLevel() const;
};

#ifndef CTILEPT_DECLARE_ONLY
CTILEPT_INLINE CTilePt::CTilePt(const EVec3 &v)
{
    mX = (int)v.x;
    mY = (int)v.y;
    mLevel = 1;
}
CTILEPT_INLINE EVec3 CTilePt::GetEVec3() const { return EVec3(mX, mY, mLevel); }
CTILEPT_INLINE EVec3 CTilePt::GetEVec3M() const { return EVec3(mY, mX, mLevel); }
CTILEPT_INLINE f32 CTilePt::GetXf() const { return mX; }
CTILEPT_INLINE f32 CTilePt::GetYf() const { return mY; }
CTILEPT_INLINE CTilePt::CTilePt() { mLevel = 0; }
CTILEPT_INLINE CTilePt::CTilePt(const CTilePt &other)
{
    mX = other.mX;
    mY = other.mY;
    mLevel = other.mLevel;
}
CTILEPT_INLINE CTilePt::CTilePt(const FTilePt &tile, int level)
{
    mX = tile.mX >> 4;
    mY = tile.mY >> 4;
    mLevel = level;
}
CTILEPT_INLINE CTilePt::CTilePt(int x, int y, int level)
{
    mX = x;
    mY = y;
    if (mX != x)
        mX = 0;
    if (mY != y)
        mY = 0;
    mLevel = level;
}
CTILEPT_INLINE CTilePt::CTilePt(f32 x, f32 y, int level)
{
    mX = (int)x;
    mY = (int)y;
    if (mX != (int)x)
        mX = 0;
    if (mY != (int)y)
        mY = 0;
    mLevel = level;
}
CTILEPT_INLINE CTilePt::CTilePt(eCTilePtDir dir, int level)
{
    *this = sDirections[dir];
    mLevel = level;
}
CTILEPT_INLINE CTilePt::~CTilePt() {}
CTILEPT_INLINE CTilePt &CTilePt::operator=(const CTilePt &other)
{
    mX = other.mX;
    mY = other.mY;
    mLevel = other.mLevel;
    return *this;
}
CTILEPT_INLINE bool CTilePt::operator==(const CTilePt &other) const { return other.mX == mX && other.mY == mY; }
CTILEPT_INLINE bool CTilePt::operator!=(const CTilePt &other) const { return other.mX != mX || other.mY != mY; }
CTILEPT_INLINE bool CTilePt::operator<(const CTilePt &other) const
{
    return mX < other.mX || (mX == other.mX && mY < other.mY);
}
CTILEPT_INLINE CTilePt &CTilePt::operator+=(const CTilePt &other)
{
    mX += other.mX;
    mY += other.mY;
    return *this;
}
CTILEPT_INLINE CTilePt &CTilePt::operator-=(const CTilePt &other)
{
    mX -= other.mX;
    mY -= other.mY;
    return *this;
}
CTILEPT_INLINE_PLUS CTilePt CTilePt::operator+(const CTilePt &other) const
{
    return CTilePt(mX + other.mX, mY + other.mY, mLevel);
}
CTILEPT_INLINE FTilePt CTilePt::ToFTilePt() const
{
    FTilePt tile;
    FTilePt::SetInteger(&tile.mX, mX);
    FTilePt::SetFrac(&tile.mX, 8);
    FTilePt::SetInteger(&tile.mY, mY);
    FTilePt::SetFrac(&tile.mY, 8);
    return tile;
}
CTILEPT_INLINE void CTilePt::Get(int *x, int *y) const
{
    *x = mX;
    *y = mY;
}
CTILEPT_INLINE int CTilePt::SetX(int x) { return mX = x; }
CTILEPT_INLINE int CTilePt::SetY(int y) { return mY = y; }
CTILEPT_INLINE void CTilePt::Set(int x, int y)
{
    mX = x;
    mY = y;
}
CTILEPT_INLINE void CTilePt::Set(int x, int y, int level)
{
    mX = x;
    mY = y;
    mLevel = level;
}
CTILEPT_INLINE void CTilePt::Set(f32 x, f32 y, int level)
{
    mX = (int)x;
    mY = (int)y;
    mLevel = level;
}
CTILEPT_INLINE void CTilePt::SetLevel(int level) { mLevel = level; }
#endif

#endif
