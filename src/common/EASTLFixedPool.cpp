#include "common/eastl.h"

namespace eastl {

// The library's: threads the free list through the memory. The last block's link is null.
void fixed_pool_base::init(void *memory, unsigned int memorySize, unsigned int nodeSize,
                           unsigned int alignment, unsigned int)
{
    if (!alignment)
        alignment = 1;
    if (nodeSize < sizeof(Link))
        nodeSize = (sizeof(Link) + alignment - 1) & ~(alignment - 1);
    memorySize = memorySize / nodeSize * nodeSize;

    Link *link = (Link *)(((unsigned int)memory + (alignment - 1)) & ~(alignment - 1));
    Link *const last = (Link *)((char *)memory + memorySize - nodeSize);
    mpHead = link;
    while (link < last) {
        link->mpNext = (Link *)((char *)link + nodeSize);
        link = link->mpNext;
    }
    link->mpNext = 0;
}

} // namespace eastl
