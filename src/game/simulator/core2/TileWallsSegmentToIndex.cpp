#include "game/simulator/core/FixedWorld.h"

// The place of a segment's pattern: its bit number, and one or two on for a diagonal's far sides.
int TileWalls::SegmentToIndexOutOfLine(int segment, int side)
{
    return SegmentToIndex(segment, side);
}
