#ifndef BASE_CORE_EHASHTABLE_H
#define BASE_CORE_EHASHTABLE_H

#include "common/types.h"
#include "base/core/TLinkedList.h"

// What callers hold a position with; the engine never defines it.
class HTIteratorPtrType;

// Our name: the Wii symbols have none for the table's node.
struct EHashTableNode {
    EHashTableNode *mLast;     // 0x00  every entry, in the order added
    EHashTableNode *mNext;     // 0x04
    EHashTableNode *mNextHash; // 0x08  the next entry in the same slot
    u32 mKey;                  // 0x0c
    u32 mValue;                // 0x10
};

// Wii: EHashTable, words by word; a key's slot is the key modulo the table's size. Its entries
// are also on one list, which is how RemoveAll and SetTableSize reach them.
class EHashTable {
public:
    TLinkedList<EHashTableNode, 0, 4> mList; // 0x0
    EHashTableNode **mTable;                 // 0x8
    u32 mTableSize;                          // 0xc

    EHashTable(int tableSize);
    ~EHashTable();

    void InitTable(int tableSize);
    void ClearTable();
    // Returns null when the key is there already, unless duplicates are allowed.
    HTIteratorPtrType *Insert(u32 key, u32 value, bool allowDuplicate);
    HTIteratorPtrType *InsertNew(u32 slot, u32 key, u32 value);
    void Remove(HTIteratorPtrType *position);
    void Remove(u32 slot, HTIteratorPtrType *position);
    HTIteratorPtrType *Find(u32 key, u32 *value) const;
    HTIteratorPtrType *FindNext(HTIteratorPtrType *position, u32 *value) const;
    HTIteratorPtrType *Find(u32 slot, u32 key) const;
    void RemoveAll();
    int GetSize() const;
    void AutoSizeTable();
    void SetTableSize(int tableSize);
};

#endif
