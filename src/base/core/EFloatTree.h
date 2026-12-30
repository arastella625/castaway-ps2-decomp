#ifndef BASE_CORE_EFLOATTREE_H
#define BASE_CORE_EFLOATTREE_H

#include "common/types.h"
#include "base/core/TLinkedList.h"

struct EFloatTreeNode {
    EFloatTreeNode *mLeft;   // 0x00
    EFloatTreeNode *mRight;  // 0x04
    EFloatTreeNode *mParent; // 0x08
    EFloatTreeNode *mLast;   // 0x0c  the list, in key order
    EFloatTreeNode *mNext;   // 0x10
    int mColor;              // 0x14  1 is red
    u32 mValue;              // 0x18
    f32 mKey;                // 0x1c
};

// Wii: EFloatTree, ERedBlackTree with a float for a key. The two fields of the node are the
// other way round, and the empty branches have their own shared node.
class EFloatTree {
public:
    TLinkedList<EFloatTreeNode, 12, 16> mList; // 0x0
    EFloatTreeNode *mRoot;                  // 0x8

    EFloatTree();
    ~EFloatTree() { RemoveAll(); }

    // Returns null when the key is there already, unless duplicates are allowed.
    EFloatTreeNode *Insert(f32 key, u32 value, bool allowDuplicate);
    EFloatTreeNode *InsertAt(EFloatTreeNode *parent, f32 key, u32 value);
    void Remove(EFloatTreeNode *node);
    void RemoveAll();

    void InsertFixup(EFloatTreeNode *node);
    void RemoveFixup(EFloatTreeNode *node);

    // Inlined on PS2.
    void RotateLeft(EFloatTreeNode *node)
    {
        EFloatTreeNode *child = node->mRight;
        node->mRight = child->mLeft;
        if (child->mLeft != &m_sentinel)
            child->mLeft->mParent = node;
        if (child != &m_sentinel)
            child->mParent = node->mParent;
        if (node->mParent) {
            if (node == node->mParent->mLeft)
                node->mParent->mLeft = child;
            else
                node->mParent->mRight = child;
        } else {
            mRoot = child;
        }
        child->mLeft = node;
        if (node != &m_sentinel)
            node->mParent = child;
    }
    void RotateRight(EFloatTreeNode *node)
    {
        EFloatTreeNode *child = node->mLeft;
        node->mLeft = child->mRight;
        if (child->mRight != &m_sentinel)
            child->mRight->mParent = node;
        if (child != &m_sentinel)
            child->mParent = node->mParent;
        if (node->mParent) {
            if (node == node->mParent->mRight)
                node->mParent->mRight = child;
            else
                node->mParent->mLeft = child;
        } else {
            mRoot = child;
        }
        child->mRight = node;
        if (node != &m_sentinel)
            node->mParent = child;
    }

    static EFloatTreeNode m_sentinel; // 0x49FCE0
};

#endif
