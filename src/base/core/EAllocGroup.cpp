#include "base/core/EAllocGroup.h"
#include "base/core/engine/dependencies/EAHeap.h"

EAllocGroup::EAllocGroup(int blockSize)
{
    mBlockSize = blockSize;
    mUsed = blockSize * 2;
    mHeap = MainHeap();
}

void EAllocGroup::SetAllocHeap(EAHeap *heap)
{
    mHeap = heap;
}

static inline int AlignUp(int value, int alignment)
{
    int mask = alignment - 1;
    return (value + mask) & ~mask;
}

void *EAllocGroup::Alloc(u32 size, int alignment)
{
    if (size >= mBlockSize || alignment > 16) {
        void *block = mHeap->MallocAlignedWrapper(size, alignment, 0, 0);
        if (block)
            AddHead((u32)block);
        return block;
    } else {
        int offset = AlignUp(mUsed, alignment);
        int end = offset + size;
        if (end >= (int)mBlockSize) {
            void *block = mHeap->MallocAlignedWrapper(mBlockSize, 16, 0, 0);
            if (block) {
                AddTail((u32)block);
                mUsed = size;
            }
            return block;
        } else {
            void *block = (u8 *)mList.mTail->mData + offset;
            mUsed = end;
            return block;
        }
    }
}

void EAllocGroup::Validate()
{
}

inline void EAllocGroup::DeallocateAllInline()
{
    for (ENodeListNode *node = mList.mTail; node; node = node->mLast)
        mHeap->Free((void *)node->mData);
    RemoveAll();
    mUsed = mBlockSize * 2;
}

void EAllocGroup::DeallocateAll()
{
    DeallocateAllInline();
}

void EAllocGroup::MoveContents(EAllocGroup &other)
{
    DeallocateAllInline();
    mUsed = other.mUsed;
    int blockSize = other.mBlockSize;
    mBlockSize = blockSize;
    mHeap = other.mHeap;
    other.mUsed = blockSize * 2;
    ENodeList::MoveContents(other);
}

void EAllocGroup::RemoveAllocExternal(void *block)
{
    NLIteratorPtrType *position = Search((u32)block);
    if (position)
        Remove(position);
}
