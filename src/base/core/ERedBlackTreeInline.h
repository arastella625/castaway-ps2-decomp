#ifndef BASE_CORE_EREDBLACKTREEINLINE_H
#define BASE_CORE_EREDBLACKTREEINLINE_H

// The searches and inserts as inlines, for ERedBlackTree.cpp and for EStream's operator<<, which
// has them in its own body.
#include "base/core/ERedBlackTree.h"

// Returns the node with the key, or the node a new one would hang from; null in an empty tree.
// The body has its own name because the functions after it inline it.
static inline ERedBlackTreeNode *FindKeyOrParentInline(const ERedBlackTree *tree, u32 key)
{
    ERedBlackTreeNode *node = tree->mRoot;
    ERedBlackTreeNode *parent = 0;
    while (node != &ERedBlackTree::m_sentinel) {
        if (key == node->mKey)
            return node;
        parent = node;
        node = key < node->mKey ? node->mLeft : node->mRight;
    }
    return parent;
}

static inline ERedBlackTreeNode *SetValueInline(ERedBlackTree *tree, u32 key, u32 value)
{
    ERedBlackTreeNode *node = FindKeyOrParentInline(tree, key);
    if (node && node->mKey == key) {
        node->mValue = value;
        return node;
    }
    return tree->InsertAt(node, key, value);
}

// The node a duplicate would hang from.
static inline ERedBlackTreeNode *FindParentInline(const ERedBlackTree *tree, u32 key)
{
    ERedBlackTreeNode *node = tree->mRoot;
    ERedBlackTreeNode *parent = 0;
    while (node != &ERedBlackTree::m_sentinel) {
        parent = node;
        node = key < node->mKey ? node->mLeft : node->mRight;
    }
    return parent;
}

static inline ERedBlackTreeNode *InsertInline(ERedBlackTree *tree, u32 key, u32 value, bool allowDuplicate)
{
    ERedBlackTreeNode *parent;
    if (allowDuplicate) {
        parent = FindParentInline(tree, key);
    } else {
        parent = FindKeyOrParentInline(tree, key);
        if (parent && parent->mKey == key)
            return 0;
    }
    return tree->InsertAt(parent, key, value);
}

#endif
