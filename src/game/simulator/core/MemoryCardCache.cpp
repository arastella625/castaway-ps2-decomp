#include "game/simulator/core/MemoryCardCache.h"
#include "game/level/EResourceManager.h"
#include "game/simulator/core2/TreeStack.h"

// Frees the subsections and the buffer, and clears the flags.
void MemoryCardCache::Destroy()
{
    DestroySubsectionCache();
    if (mBuffer) {
        ResourceHeap()->Free(mBuffer);
        mBuffer = 0;
    }
    field_0x14 = false;
    field_0x18 = false;
    field_0x1c = false;
}
