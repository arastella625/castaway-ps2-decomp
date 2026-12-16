#ifndef COMMON_ENODELIST_H
#define COMMON_ENODELIST_H

#include "common/types.h"

// Wii: NLIteratorPtrType, one node of an ENodeList. RemoveAll frees them from the tail along
// the second word.
struct NLIteratorPtrType {
    u32 mValue;               // 0x0
    NLIteratorPtrType *mPrev; // 0x4
    NLIteratorPtrType *mNext; // 0x8
};

// Wii: ENodeList, a doubly linked list of words. The bodies are the engine's, not written yet.
class ENodeList {
public:
    NLIteratorPtrType *mHead; // 0x0
    NLIteratorPtrType *mTail; // 0x4

    ENodeList() { mHead = mTail = 0; }
    ~ENodeList() { RemoveAll(); }
    void Remove(NLIteratorPtrType *node); // 0x3DCE68
    void AddHead(u32 value);              // 0x3DCED0
    void AddTail(u32 value);              // 0x3DCF30
    void RemoveAll();                     // 0x3DD0C0
    NLIteratorPtrType *Search(u32 value) const; // 0x3DD150
    NLIteratorPtrType *Head() const { return mHead; }
    NLIteratorPtrType *Tail() const { return mTail; }
};

// Wii: TNodeList<T>, the same list by type.
template <class T> class TNodeList : public ENodeList {
public:
    int field_0x8; // 0x8  the constructor's bool

    TNodeList(bool a) { field_0x8 = a; }
    void AddHead(T value) { ENodeList::AddHead((u32)value); }
    void AddTail(T value) { ENodeList::AddTail((u32)value); }
    NLIteratorPtrType *Search(T value) const { return ENodeList::Search((u32)value); }
    static T GetValue(NLIteratorPtrType *node) { return (T)node->mValue; }
};

#endif
