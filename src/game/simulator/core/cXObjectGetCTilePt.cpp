#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/cXObject.h"

// The body several files have inline (cXObject.cpp, ObjectModule.cpp), as the function the
// others call.
CTilePt cXObject::GetCTilePt() const
{
    return CTilePt(mTileX >> 4, mTileY >> 4, mLevel);
}
