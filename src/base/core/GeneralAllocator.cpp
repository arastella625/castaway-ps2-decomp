#include "base/core/GeneralAllocator.h"
#include "common/StringFunctions.h"

namespace EA {
namespace Allocator {

void GeneralAllocator::SetAllocatorName(const char *name)
{
    if (name) {
        strncpy(mName, name, sizeof(mName));
        mName[sizeof(mName) - 1] = 0;
    }
}

void GeneralAllocator::UnlinkCoreBlock(CoreBlock *block)
{
    block->mPrev->mNext = block->mNext;
    block->mNext->mPrev = block->mPrev;
}

GeneralAllocator::CoreBlock *GeneralAllocator::FindCoreBlockForAddress(const void *address) const
{
    for (CoreBlock *block = mHeadCoreBlock.mPrev; block != &mHeadCoreBlock; block = block->mPrev) {
        if ((u32)address >= (u32)block && (u32)address < (u32)block + block->mSize)
            return block;
    }
    return 0;
}

// Gives a block back to whoever supplied it. Returns whether there was someone to take it.
bool GeneralAllocator::FreeCore(CoreBlock *block, bool trim)
{
    bool freed = false;
    if (block->mShouldFree || (trim && block->mShouldTrim)) {
        if (block->mCoreFree) {
            block->mCoreFree(this, block, block->mSize, block->mContext);
            freed = true;
        }
    }
    return freed;
}

} // namespace Allocator
} // namespace EA
