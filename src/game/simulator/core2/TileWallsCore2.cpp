#include "game/simulator/core/FixedWorld.h"

#include "common/eastl.h"

// Wii core2: TileWalls's small functions. The class's file is core/TileWalls.cpp; the
// functions with a jump table each have a file of their own (TileWallsDirToWallSeg.cpp,
// TileWallsGetWallBetween.cpp, TileWallsGetOppositeSegment.cpp).
//
// The styles are a u16 per segment from +8 (Wii GetStyle); the header still covers them with
// padding, so these functions reach them through Styles().
static inline u16 *Styles(TileWalls *walls)
{
    return (u16 *)((u8 *)walls + 8);
}

static inline const u16 *Styles(const TileWalls *walls)
{
    return (const u16 *)((const u8 *)walls + 8);
}

// HasWall as First inlines it: through a bool, GCC tests the first segment as bit != 0.
static inline bool HasWallBit(const TileWalls *walls, int segment)
{
    return (walls->mSegments & segment) == segment;
}

// Wii: IndexToSegment(int, DiagonalSideSelector *), inlined here.
static inline int IndexToSegment(int index, int *side)
{
    if (side)
        *side = 0;
    return 1 << index;
}

int TileWalls::IsSingleWall(int segment)
{
    return IsSingleWallInline(segment);
}

TileWalls::TileWalls()
{
    memset(this, 0, 0x38);
}

// Through void pointers GCC calls memcpy, as the game does; with the class's own pointers it
// expands the copy into loads and stores.
TileWalls::TileWalls(const TileWalls &other)
{
    void *to = this;
    const void *from = &other;
    memcpy(to, from, 0x38);
}

TileWalls &TileWalls::operator=(const TileWalls &other)
{
    void *to = this;
    const void *from = &other;
    memcpy(to, from, 0x38);
    return *this;
}

int TileWalls::GetStyle(int segment) const
{
    IsSingleWallInline(segment);
    return mStyles[SegmentToIndex(segment, 0)];
}

// Wii: SetStyle(WallStyle, TileWallsSegment).
int TileWalls::SetStyle(int style, int segment)
{
    u16 *styles = Styles(this);
    // Through IndexToSegment the bit stays 1 << i; written in place, GCC tests
    // (segment >> i) & 1 instead.
    for (u32 i = 0; i < 6; i++) {
        if (IndexToSegment(i, 0) & segment)
            styles[i] = style;
    }
    return segment;
}

// A diagonal has no styles of its own on either side yet.
int TileWalls::AddWall(int segment)
{
    IsSingleWallInline(segment);
    CanAdd(segment);
    mSegments |= segment;
    if (segment == 0x10 || segment == 0x20) {
        Styles(this)[0] = 0;
        Styles(this)[6] = 0;
    }
    return segment;
}

void TileWalls::RemoveWall(int segment)
{
    IsSingleWallInline(segment);
    mSegments &= ~segment;
}

void TileWalls::RemoveAllWalls()
{
    mSegments = 0;
}

// The lowest segment with a wall, 0 for none.
int TileWalls::First() const
{
    if (mSegments) {
        int segment = 1;
        while (!HasWallBit(this, segment))
            segment <<= 1;
        IsSingleWallInline(segment);
        return segment;
    }
    return 0;
}

// The next segment above this one with a wall, 0 past the diagonals.
int TileWalls::Next(int segment) const
{
    IsSingleWallInline(segment);
    do {
        segment <<= 1;
    } while ((mSegments & segment) != segment && segment < 0x20);
    if (segment >= 0x20)
        return 0;
    return segment;
}

int TileWalls::GetFloorValue(int side) const
{
    if ((u32)(side - 1) <= 1)
        return Styles(this)[0];
    return Styles(this)[6];
}

// Indexed from the start of the object: through Styles() GCC keeps this + 8 in a register.
int TileWalls::SetFloorValue(int floor, int side)
{
    u16 *words = (u16 *)this;
    int old;
    if ((u32)(side - 1) <= 1) {
        old = words[4];
        words[4] = floor;
    } else {
        old = words[10];
        words[10] = floor;
    }
    return old;
}

// Wii: IndexToSegment whole: indices 4 to 7 are the four sides of the two diagonals.
static inline int PatternIndexToSegment(int index, int *side)
{
    int segment = 1 << index;
    *side = 0;
    if (segment >= 0x10) {
        if (segment == 0x10) {
            *side = 2;
        } else if (segment == 0x20) {
            segment = 0x10;
            *side = 4;
        } else if (segment == 0x40) {
            segment = 0x20;
            *side = 1;
        } else if (segment == 0x80) {
            segment = 0x20;
            *side = 3;
        }
    }
    return segment;
}

// Wii: SetPattern(WallPattern, TileWallsSegment, DiagonalSideSelector), which returns the
// segment. A diagonal with no side given is side 4 of the first and side 1 of the second.
int TileWalls::SetPattern(int pattern, int segment, int side)
{
    if (segment == 0x10 && side == 0)
        side = 4;
    else if (segment == 0x20 && side == 0)
        side = 1;
    for (u32 i = 0; i < 8; i++) {
        int indexSide;
        if ((PatternIndexToSegment(i, &indexSide) & segment) && indexSide == side)
            mPatterns[i] = pattern;
    }
    return segment;
}

TileWalls::~TileWalls()
{
}

int TileWalls::RotateSegment(int segment, int quarterTurns)
{
    return sRotateSegmentLookup[quarterTurns][segment];
}
