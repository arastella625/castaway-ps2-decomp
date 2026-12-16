#ifndef BASE_CORE_ESTRINGTREE_H
#define BASE_CORE_ESTRINGTREE_H

#include "common/types.h"
#include "base/core/TLinkedList.h"
#include "common/EString.h"

struct EStringTreeNode {
    EStringTreeNode *mLeft;   // 0x00
    EStringTreeNode *mRight;  // 0x04
    EStringTreeNode *mParent; // 0x08
    EStringTreeNode *mLast;   // 0x0c  the list, in key order
    EStringTreeNode *mNext;   // 0x10
    int mColor;               // 0x14
    u32 mValue;               // 0x18
    EString mKey;             // 0x1c
};

// ERedBlackTree with strings for keys. Our name: the Wii has no copy, and the PS2 name list
// gives the constructor's address to EString2::StrLenC16.
class EStringTree {
public:
    TLinkedList<EStringTreeNode, 12, 16> mList; // 0x0
    EStringTreeNode *mRoot;                     // 0x8

    EStringTree();                                             // 0x3DEF50
    EStringTreeNode *Find(const char *key, u32 *value) const;  // 0x3DEF88
    void RemoveAll();                                          // 0x3DF038

    static EStringTreeNode m_sentinel; // 0x49FD58
};

#endif
