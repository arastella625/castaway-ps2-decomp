#include "game/simulator/core/ObjectModule.h"

#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/cXObject.h"

static inline CTilePt TileOf(cXObject *object)
{
    return CTilePt(object->mTileX >> 4, object->mTileY >> 4, object->mLevel);
}

static inline cXObject *ParentOf(cXObject *object)
{
    return object->mModule->GetObjectFromID(object->GetData(0x1a));
}

// Wii's name. What is left of a check: every object's tile is worked out, and its outermost
// container's, and nothing is done with either.
int ObjectModule::CheckIntegrity()
{
    cFixedWorld *world = GetFixedWorld();
    do {
        world->GetXSize();
        world->GetYSize();
    } while (0);
    for (cXObject *object = mFirst; object; object = object->GetNext()) {
        CTilePt tile = TileOf(object);
        cXObject *top = object;
        while (ParentOf(top))
            top = ParentOf(top);
        if (top != object)
        {
            u32 spare[4]; // 16 bytes of the frame that nothing uses
            TileOf(top) != tile;
        }
        else if (!world->OutOfBounds(tile))
            GetTileObjectID(tile);
    }
    return 1;
}
