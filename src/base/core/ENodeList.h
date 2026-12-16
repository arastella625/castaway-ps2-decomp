#ifndef BASE_CORE_ENODELIST_H
#define BASE_CORE_ENODELIST_H

#include "common/types.h"
#include "base/core/TLinkedList.h"

// What callers hold a position with; the engine never defines it.
class NLIteratorPtrType;

struct ENodeListNode {
    u32 mData;            // 0x0
    ENodeListNode *mLast; // 0x4
    ENodeListNode *mNext; // 0x8
};

// Wii: ENodeList, a doubly linked list of words.
class ENodeList {
public:
    TLinkedList<ENodeListNode, 4, 8> mList; // 0x0
    int field_0x8; // set to 1 and never read (EDL's and EAllocGroup's constructors)

    ENodeList() { field_0x8 = 1; }
    ~ENodeList() { RemoveAll(); }

    void Remove(NLIteratorPtrType *position);
    // Both return the new entry, as their callers' registers show (TNodeList's operator>>).
    NLIteratorPtrType *AddHead(u32 data);
    NLIteratorPtrType *AddTail(u32 data);
    void AddTail(const ENodeList &other);
    NLIteratorPtrType *InsertAfter(NLIteratorPtrType *position, u32 data);
    NLIteratorPtrType *InsertBefore(NLIteratorPtrType *position, u32 data); // in ENodeListInline.h
    void RemoveAll();
    int GetSize() const;
    NLIteratorPtrType *Search(u32 data) const;
    void MoveContents(ENodeList &other);
};

#endif
