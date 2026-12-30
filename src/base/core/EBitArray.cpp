#include "base/core/EBitArray.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/eastl.h"

EBitArray::EBitArray()
{
    mData = 0;
    mCapacity = 0;
    mSize = 0;
    SetGrowBy(0x1000);
}

EBitArray::~EBitArray()
{
    Deallocate();
}

void *EBitArray::AllocateMemory(unsigned long size)
{
    return MainHeap()->MallocWrapper(size, 0);
}

void EBitArray::FreeMemory(void *memory)
{
    MainHeap()->Free(memory);
}

// SetSize inlines it.
static inline void DeallocateInline(EBitArray *array)
{
    array->FreeMemory(array->mData);
    array->mData = 0;
    array->mCapacity = 0;
    array->mSize = 0;
}

void EBitArray::Deallocate()
{
    DeallocateInline(this);
}

void EBitArray::SetBit(u32 index, bool value)
{
    u32 mask = 1 << (index & 31);
    u32 *word = &mData[index >> 5];
    if (value)
        *word |= mask;
    else
        *word &= ~mask;
}

void EBitArray::SetGrowBy(int bits)
{
    mGrowBy = (bits + 31) & 0xFFFFFFE0;
}

void EBitArray::SetSize(int size, int capacity)
{
    if (capacity == 0)
        capacity = size;
    capacity = (capacity + 31) & 0xFFFFFFE0;
    if (capacity == 0) {
        DeallocateInline(this);
    } else if (mCapacity == capacity) {
        if (mSize < size) {
            // BUG: the test is the wrong way round for a loop from size up to mSize, so this clears
            // nothing. Memory is cleared when it is allocated, but bits that an earlier, larger
            // size left set come back.
            for (int i = size; i < mSize; i++)
                SetBit(i, false);
        }
        mSize = size;
    } else {
        int bytes = capacity / 8;
        u32 *data = (u32 *)AllocateMemory(bytes);
        if (data) {
            if (mData) {
                int used = (u32)((mSize + 31) & 0xFFFFFFE0) / 8;
                used = used < bytes ? used : bytes;
                memcpy(data, mData, used);
                MainHeap()->Free(mData);
                memset((char *)data + used, 0, bytes - used);
            } else {
                memset(data, 0, bytes);
            }
            mData = data;
            mSize = size;
            mCapacity = capacity;
        }
    }
}

int EBitArray::GetElementCount() const
{
    return (u32)(mSize + 31) >> 5;
}
