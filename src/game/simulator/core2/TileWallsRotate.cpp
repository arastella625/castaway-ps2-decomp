#include "game/simulator/core/FixedWorld.h"

extern "C" void *memset(void *to, int value, u32 count);

#ifdef NON_MATCHING
// Fills the two tables. For each rotation: where a segment, or any set of them, goes (the four
// sides follow each other, the two diagonals swap on odd turns), and where a diagonal's side goes.
// The logic is complete: 137 words, 16 of them different, all registers. The first loop keeps i + 1 in
// a2 for the game's v1, and the second its segment in v1 for a0. Tried: `turned` copied from `segment`,
// separate, or the only variable; both declaration orders; the indices declared outside; a pointer to
// the entry; the turns counted down; and 1 << i written out in the second loop.
void TileWalls::GenerateRotationLookups()
{
    for (int rotation = 0; rotation < 4; rotation++) {
        memset(sRotateSegmentLookup[rotation], 0, sizeof(sRotateSegmentLookup[rotation]));
        for (int i = 0; i < 6; i++) {
            int segment = 1 << i;
            u32 turned = 1 << i;
            if (segment == 0x20) {
                if (rotation & 1)
                    sRotateSegmentLookup[rotation][segment] = 0x10;
                else
                    sRotateSegmentLookup[rotation][segment] = segment;
            } else if (segment == 0x10) {
                if (rotation & 1)
                    sRotateSegmentLookup[rotation][segment] = 0x20;
                else
                    sRotateSegmentLookup[rotation][segment] = segment;
            } else {
                for (int turn = 0; turn < rotation; turn++) {
                    turned <<= 1;
                    if (turned > 8)
                        turned = 1;
                }
                sRotateSegmentLookup[rotation][segment] = turned;
            }
        }
        for (int segments = 1; segments < 0x40; segments++) {
            if (sRotateSegmentLookup[rotation][segments] == 0) {
                for (int i = 0; i < 6; i++) {
                    int segment = 1 << i;
                    if (segments & segment)
                        sRotateSegmentLookup[rotation][segments] |= sRotateSegmentLookup[rotation][segment];
                }
            }
        }
        memset(sRotateDiagonalLookup[rotation], 0, sizeof(sRotateDiagonalLookup[rotation]));
        for (int side = 1; side < 5; side++) {
            int turned = side + rotation;
            if (turned > 4)
                turned -= 4;
            sRotateDiagonalLookup[rotation][side] = turned;
        }
    }
}
#endif

// Turns the tile's walls by quarter turns, with their styles, patterns and placements, and the
// floors on the two sides of a diagonal.
void TileWalls::Rotate(int quarterTurns)
{
    TileWalls turned(*this);
    turned.mRotation = (turned.mRotation + quarterTurns) & 3;
    turned.RemoveAllWalls();
    for (int segment = First(); segment; segment = Next(segment)) {
        int to = RotateSegment(segment, quarterTurns);
        turned.AddWall(to);
        turned.SetStyle(GetStyle(segment), to);
        if (segment == 0x20) {
            turned.SetPattern(GetPattern(segment, 1), to, RotateDiagonal((DiagonalSideSelector)1, quarterTurns));
            turned.SetPattern(GetPattern(segment, 3), to, RotateDiagonal((DiagonalSideSelector)3, quarterTurns));
            turned.SetFloorValue(GetFloorValue(3), RotateDiagonal((DiagonalSideSelector)3, quarterTurns));
            turned.SetFloorValue(GetFloorValue(1), RotateDiagonal((DiagonalSideSelector)1, quarterTurns));
        } else if (segment == 0x10) {
            turned.SetPattern(GetPattern(segment, 2), to, RotateDiagonal((DiagonalSideSelector)2, quarterTurns));
            turned.SetPattern(GetPattern(segment, 4), to, RotateDiagonal((DiagonalSideSelector)4, quarterTurns));
            turned.SetFloorValue(GetFloorValue(2), RotateDiagonal((DiagonalSideSelector)2, quarterTurns));
            turned.SetFloorValue(GetFloorValue(4), RotateDiagonal((DiagonalSideSelector)4, quarterTurns));
        } else {
            turned.SetPattern(GetPattern(segment, 0), to, 0);
        }
        turned.SetPlacement(GetPlacement(segment), to);
    }
    *this = turned;
}
