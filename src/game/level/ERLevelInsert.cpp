#include "base/core/FastAllocPool.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/FastSqrt.h"
#include "game/level/EOrderTableData.h"
#include "game/level/ERLevel.h"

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
