#ifndef BASE_CORE_ENODELIST_H
#define BASE_CORE_ENODELIST_H

#include "common/types.h"
#include "base/core/TLinkedList.h"

// Wii: NLIteratorPtrType, what callers hold a position with: the node itself, the same three
// words as ENodeListNode. RemoveAll frees them from the tail along the second word.
struct NLIteratorPtrType {
    u32 mValue;               // 0x0
    NLIteratorPtrType *mPrev; // 0x4
    NLIteratorPtrType *mNext; // 0x8
};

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
    // TNodeList's constructor passes its bool on (DirectInteractor's menu objects).
    ENodeList(bool a) { field_0x8 = a; }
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
    NLIteratorPtrType *Head() const { return (NLIteratorPtrType *)mList.mHead; }
    // Wii's name, inlined on PS2 (DirectInteractor::ExecuteActionMenu).
    bool IsEmpty() const { return mList.mHead == 0; }
    NLIteratorPtrType *Tail() const { return (NLIteratorPtrType *)mList.mTail; }
};

#endif
