#include "base/core/EHashTable.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/eastl.h"

EHashTable::EHashTable(int tableSize)
{
    InitTable(tableSize);
}

EHashTable::~EHashTable()
{
    RemoveAll();
    MainHeap()->Free(mTable);
    mTable = 0;
}

void EHashTable::InitTable(int tableSize)
{
    mTable = (EHashTableNode **)MainHeap()->MallocWrapper(tableSize * sizeof(EHashTableNode *), 0);
    mTableSize = tableSize;
    ClearTable();
}

void EHashTable::ClearTable()
{
    memset(mTable, 0, mTableSize * sizeof(EHashTableNode *));
}

HTIteratorPtrType *EHashTable::Insert(u32 key, u32 value, bool allowDuplicate)
{
    u32 slot = key % mTableSize;
    HTIteratorPtrType *position;
    if (allowDuplicate)
        position = InsertNew(slot, key, value);
    else if (Find(slot, key))
        position = 0;
    else
        position = InsertNew(slot, key, value);
    return position;
}

HTIteratorPtrType *EHashTable::InsertNew(u32 slot, u32 key, u32 value)
{
    EHashTableNode *node = (EHashTableNode *)MainHeap()->MallocWrapper(sizeof(EHashTableNode), 0);
    if (!node)
        return 0;
    node->mKey = key;
    node->mValue = value;
    EHashTableNode **link = &mTable[slot];
    node->mNextHash = *link;
    *link = node;
    mList.AddTail(node);
    return (HTIteratorPtrType *)node;
}

void EHashTable::Remove(HTIteratorPtrType *position)
{
    Remove(((EHashTableNode *)position)->mKey % mTableSize, position);
}

void EHashTable::Remove(u32 slot, HTIteratorPtrType *position)
{
    EHashTableNode **link = &mTable[slot];
    EHashTableNode *node = *link;
    while (node && node != (EHashTableNode *)position) {
        link = &node->mNextHash;
        node = node->mNextHash;
    }
    *link = node->mNextHash;
    mList.Remove(node);
    MainHeap()->Free(node);
}

HTIteratorPtrType *EHashTable::Find(u32 key, u32 *value) const
{
    for (EHashTableNode *node = mTable[key % mTableSize]; node; node = node->mNextHash) {
        if (node->mKey == key) {
            if (value)
                *value = node->mValue;
            return (HTIteratorPtrType *)node;
        }
    }
    return 0;
}

HTIteratorPtrType *EHashTable::FindNext(HTIteratorPtrType *position, u32 *value) const
{
    EHashTableNode *node = (EHashTableNode *)position;
    u32 key = node->mKey;
    for (node = node->mNextHash; node; node = node->mNextHash) {
        if (node->mKey == key) {
            if (value)
                *value = node->mValue;
            return (HTIteratorPtrType *)node;
        }
    }
    return 0;
}

HTIteratorPtrType *EHashTable::Find(u32 slot, u32 key) const
{
    for (EHashTableNode *node = mTable[slot]; node; node = node->mNextHash) {
        if (node->mKey == key)
            return (HTIteratorPtrType *)node;
    }
    return 0;
}

// BUG: the entries come from MainHeap and go back through operator delete, not MainHeap's Free
// as in Remove. Both end in the same heap.
void EHashTable::RemoveAll()
{
    mList.DeleteAll();
    memset(mTable, 0, mTableSize * sizeof(EHashTableNode *));
}

int EHashTable::GetSize() const
{
    return mList.GetSize();
}

// Sizes the table to one less than the power of two that holds every entry.
void EHashTable::AutoSizeTable()
{
    int count = mList.GetSize();
    int tableSize = 1;
    while (tableSize < count)
        tableSize <<= 1;
    if (tableSize > 1)
        tableSize--;
    SetTableSize(tableSize);
}

#ifdef NON_MATCHING
// 3 of 50 words differ. Our loop keeps the zero of the divide-by-zero check in a3, loaded
// before the loop; the game compares with the zero register and has a nop there. Tried
// while, do/while and for with a break, locals for the slot, the count and the key, and
// mTable[slot] written out twice.
void EHashTable::SetTableSize(int tableSize)
{
    if (mTableSize != tableSize) {
        // PS2 works the size out before the old table goes.
        const u32 size = tableSize * sizeof(EHashTableNode *);
        MainHeap()->Free(mTable);
        mTable = 0;
        mTable = (EHashTableNode **)MainHeap()->MallocWrapper(size, 0);
        mTableSize = tableSize;
        ClearTable();
        for (EHashTableNode *node = mList.Head(); node; node = node->mNext) {
            EHashTableNode **link = &mTable[node->mKey % mTableSize];
            node->mNextHash = *link;
            *link = node;
        }
    }
}
#endif
