#ifndef BASE_CORE_EREDBLACKTREE_H
#define BASE_CORE_EREDBLACKTREE_H

#include "common/types.h"
#include "base/core/TLinkedList.h"

struct ERedBlackTreeNode {
    ERedBlackTreeNode *mLeft;   // 0x00
    ERedBlackTreeNode *mRight;  // 0x04
    ERedBlackTreeNode *mParent; // 0x08
    ERedBlackTreeNode *mLast;   // 0x0c  the list, in key order
    ERedBlackTreeNode *mNext;   // 0x10
    int mColor;                 // 0x14  1 is red
    u32 mKey;                   // 0x18
    u32 mValue;                 // 0x1c
};

// Wii: ERedBlackTree, words by word, sorted. Empty branches point at one shared node, and every
// node is also on a list in key order, so a walk or a count never touches the tree.
class ERedBlackTree {
public:
    TLinkedList<ERedBlackTreeNode, 12, 16> mList; // 0x0
    ERedBlackTreeNode *mRoot;                     // 0x8

    ERedBlackTree();
    ~ERedBlackTree() { RemoveAll(); }

    u32 &operator[](u32 key);
    ERedBlackTreeNode *FindKeyOrParent(u32 key) const;
    ERedBlackTreeNode *SetValue(u32 key, u32 value);
    // Returns null when the key is there already, unless duplicates are allowed.
    ERedBlackTreeNode *Insert(u32 key, u32 value, bool allowDuplicate);
    ERedBlackTreeNode *InsertAt(ERedBlackTreeNode *parent, u32 key, u32 value);
    bool Remove(u32 key);
    void Remove(ERedBlackTreeNode *node);
    ERedBlackTreeNode *Find(u32 key, u32 *value) const;
    void RemoveAll();
    int GetSize() const;
    ERedBlackTree &operator=(const ERedBlackTree &other);
    void SetValues(const ERedBlackTree &other, bool allowDuplicate);

    // Wii's names, inlined on PS2 (SAnimator2's particle trees): the list in key order.
    ERedBlackTreeNode *Head() const { return mList.mHead; }
    static ERedBlackTreeNode *Next(ERedBlackTreeNode *node) { return node->mNext; }
    static u32 GetValue(ERedBlackTreeNode *node) { return node->mValue; }

    void InsertFixup(ERedBlackTreeNode *node);
    void RemoveFixup(ERedBlackTreeNode *node);

    // Inlined on PS2.
    void RotateLeft(ERedBlackTreeNode *node)
    {
        ERedBlackTreeNode *child = node->mRight;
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
    void RotateRight(ERedBlackTreeNode *node)
    {
        ERedBlackTreeNode *child = node->mLeft;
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

    static ERedBlackTreeNode m_sentinel; // 0x49FD28
};

#endif
