#include "base/core/ENodeList.h"

void ENodeList::Remove(NLIteratorPtrType *position)
{
    ENodeListNode *node = (ENodeListNode *)position;
    mList.Remove(node);
    delete node;
}

NLIteratorPtrType *ENodeList::AddHead(u32 data)
{
    ENodeListNode *node = new ENodeListNode;
    if (node) {
        node->mData = data;
        mList.AddHead(node);
    }
    return (NLIteratorPtrType *)node;
}

NLIteratorPtrType *ENodeList::AddTail(u32 data)
{
    ENodeListNode *node = new ENodeListNode;
    if (node) {
        node->mData = data;
        mList.AddTail(node);
    }
    return (NLIteratorPtrType *)node;
}

void ENodeList::AddTail(const ENodeList &other)
{
    ENodeListNode *from = other.mList.Head();
    while (from) {
        ENodeListNode *next = from->mNext;
        u32 data = from->mData;
        ENodeListNode *node = new ENodeListNode;
        if (node) {
            node->mData = data;
            mList.AddTail(node);
        }
        from = next;
    }
}

// The node comes back on PS2, or null when there's no memory; on Wii nothing reads it.
NLIteratorPtrType *ENodeList::InsertAfter(NLIteratorPtrType *position, u32 data)
{
    ENodeListNode *node = new ENodeListNode;
    if (node) {
        node->mData = data;
        mList.InsertAfter((ENodeListNode *)position, node);
    }
    return (NLIteratorPtrType *)node;
}

void ENodeList::RemoveAll()
{
    mList.DeleteAll();
}

int ENodeList::GetSize() const
{
    return mList.GetSize();
}

NLIteratorPtrType *ENodeList::Search(u32 data) const
{
    for (ENodeListNode *node = mList.Head(); node; node = node->mNext) {
        if (node->mData == data)
            return (NLIteratorPtrType *)node;
    }
    return 0;
}

// Takes the other list's nodes, after freeing its own.
void ENodeList::MoveContents(ENodeList &other)
{
    mList.DeleteAll();
    ENodeListNode *head = other.mList.mHead;
    ENodeListNode *tail = other.mList.mTail;
    mList.mHead = head;
    mList.mTail = tail;
    other.mList.mHead = 0;
    other.mList.mTail = 0;
}
