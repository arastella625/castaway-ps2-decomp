#ifndef BASE_CORE_ENODELISTINLINE_H
#define BASE_CORE_ENODELISTINLINE_H

// ENodeList's inserts as inlines, for EStream's operator<<, which has them in its own body.
// base/core/ENodeList.cpp keeps AddTail's out-of-line copy (0x3DCF30) and does not include this.
#include "base/core/ENodeList.h"

inline NLIteratorPtrType *ENodeList::AddTail(u32 data)
{
    ENodeListNode *node = new ENodeListNode;
    if (node) {
        node->mData = data;
        mList.AddTail(node);
    }
    return (NLIteratorPtrType *)node;
}

// Inlined everywhere on PS2.
inline NLIteratorPtrType *ENodeList::InsertBefore(NLIteratorPtrType *position, u32 data)
{
    ENodeListNode *node = new ENodeListNode;
    if (node) {
        node->mData = data;
        mList.InsertBefore((ENodeListNode *)position, node);
    }
    return (NLIteratorPtrType *)node;
}

#endif
