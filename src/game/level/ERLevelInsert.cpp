#include "base/core/FastAllocPool.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/FastSqrt.h"
#include "engine/graphics/ERC.h"
#include "game/level/EOrderTableData.h"
#include "game/level/ERLevel.h"

extern "C" void qsort(void *base, unsigned int count, unsigned int size, int (*compare)(const void *, const void *));
extern FastAllocPool g_poolOrderTableDataObjects; // 0x50B9E8

// Wii: AllocAndCopyOTD, a member there. A block of the pool, or of the heap when the pool is empty.
static inline EOrderTableData *AllocAndCopyOTD(const EOrderTableData &entry)
{
    EOrderTableData *block = (EOrderTableData *)g_poolOrderTableDataObjects.Alloc();
    if (!block)
        block = (EOrderTableData *)MainHeap()->MallocWrapper(sizeof(EOrderTableData), 0);
    EOrderTableData *copy = 0;
    if (block) {
        *block = entry;
        copy = block;
    }
    return copy;
}

// Wii: a function. Back to the pool, or to the heap if it came from there.
static inline void FreeOTD(EOrderTableData *entry)
{
    if (g_poolOrderTableDataObjects.Contains(entry))
        g_poolOrderTableDataObjects.Free(entry);
    else
        MainHeap()->Free(entry);
}

// What DrawOrderTable sorts: an entry and the two numbers it goes by. Names ours.
struct OrderTableSortReference {
    EOrderTableData *mEntry; // 0x0
    f32 mDistance;           // 0x4  from the camera
    f32 mSortOffset;         // 0x8  the shader's
};

// By the kind of shader, then the farthest first, then the highest offset.
// 0x196E10: not measured, because asm_filter.py stops on it. Its shared `return 1` is behind the
// tests that branch to it, which makes a short loop (7 words in the game, 0x196E3C to 0x196E54)
// that ends in a branch with an empty delay slot.
int OrderTableSortReferenceCompare(const void *a, const void *b);
#ifdef NON_MATCHING
int OrderTableSortReferenceCompare(const void *a, const void *b)
{
    const OrderTableSortReference *left = (const OrderTableSortReference *)a;
    const OrderTableSortReference *right = (const OrderTableSortReference *)b;
    EOrderTableData *leftEntry = left->mEntry;
    EOrderTableData *rightEntry = right->mEntry;
    if (leftEntry->field_0x4 < rightEntry->field_0x4)
        return -1;
    if (leftEntry->field_0x4 > rightEntry->field_0x4)
        return 1;
    if (left->mDistance < right->mDistance)
        return 1;
    if (left->mDistance > right->mDistance)
        return -1;
    if (left->mSortOffset < right->mSortOffset)
        return 1;
    if (left->mSortOffset > right->mSortOffset)
        return -1;
    return leftEntry->mPlayer - rightEntry->mPlayer;
}
#endif

void ERLevel::DrawOrderTable()
{
    int count = mNumOrderTableEntries;
    if (count) {
        if (count == 1) {
            DrawOrderTableEntry(mOrderTable, mRC);
            FreeOTD(mOrderTable);
            mOrderTable = 0;
            mNumOrderTableEntries = 0;
        } else {
            u32 size = count * sizeof(OrderTableSortReference);
            OrderTableSortReference *references = (OrderTableSortReference *)MainHeap()->MallocWrapper(size, 0);
            OrderTableSortReference *reference = references;
            for (EOrderTableData *entry = mOrderTable; entry; entry = entry->mNext) {
                reference->mEntry = entry;
                reference->mDistance = *(f32 *)&entry->field_0x8[1];
                reference->mSortOffset = *(f32 *)&entry->field_0x8[2];
                reference++;
            }
            qsort(references, mNumOrderTableEntries, sizeof(OrderTableSortReference), OrderTableSortReferenceCompare);
            reference = references;
            do {
                DrawOrderTableEntry(reference->mEntry, mRC);
                FreeOTD(reference->mEntry);
                reference++;
            } while (--mNumOrderTableEntries > 0);
            mOrderTable = 0;
            MainHeap()->Free(references);
        }
        mRC->SetAlpha(1.0f);
    }
}

void ERLevel::InsertInOrderTable(EOrderTableData &entry)
{
    EOrderTableData *copy = AllocAndCopyOTD(entry);
    f32 x = entry.mPos->x - mCameraPos.x;
    f32 y = entry.mPos->y - mCameraPos.y;
    *(f32 *)&copy->field_0x8[1] = fastsqrtf(x * x + y * y);
    copy->field_0x4 &= 0x7e00;
    *(f32 *)&copy->field_0x8[2] = entry.field_0x8[0];
    copy->mNext = mOrderTable;
    mOrderTable = copy;
    mNumOrderTableEntries++;
}
