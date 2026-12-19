#include "engine/graphics/EMirrorPortal.h"

// Wii: both are plain stores, in engine/graphics.
void EMirrorPortal::SetNumCorners(int count)
{
    mNumCorners = count;
}

void EMirrorPortal::SetCorner(int index, const EVec3 &corner)
{
    mCorners[index] = corner;
}
