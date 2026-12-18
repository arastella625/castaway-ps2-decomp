#include "base/core/EMutexInline.h"
#include "base/core/engine/dependencies/EAHeap.h"

// The same bodies as FastAllocPool.cpp's, which the game inlines here.
inline FastAllocPool::FastAllocPool(char *name, void *block, int size, int count)
{
    mBlock = 0;
    mFree = 0;
    mCount = 0;
    mSize = 0;
    mAlign = 0;
    if (block && size && count) {
        Init(block, size, count);
    }
}

inline FastAllocPool::~FastAllocPool()
{
}

ProtectedAllocPool::ProtectedAllocPool(char *name, void *block, int size, int count)
    : FastAllocPool(name, block, size, count)
{
}

ProtectedAllocPool::~ProtectedAllocPool()
{
}

void *ProtectedAllocPool::Alloc()
{
    return FastAllocPool::Alloc();
}

void ProtectedAllocPool::Free(void *block)
{
    FastAllocPool::Free(block);
}
