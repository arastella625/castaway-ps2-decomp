#include "game/simulator/core/ObjDefinition.h"

// The part's place in its multi-tile object, two bytes of the sub-index.
void ObjDefinition::GetMultiTileOffsets(int *x, int *y) const
{
    *x = mSubIndex >> 8;
    *y = mSubIndex & 0xff;
}
