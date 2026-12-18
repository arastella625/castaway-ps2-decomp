#include "base/core/EFloatTree.h"

EFloatTree::EFloatTree()
{
    mRoot = &m_sentinel;
}

// Returns the node with the key, or the node a new one would hang from; null in an empty tree.
static inline EFloatTreeNode *FindKeyOrParentInline(const EFloatTree *tree, f32 key)
{
    EFloatTreeNode *node = tree->mRoot;
    EFloatTreeNode *parent = 0;
    while (node != &EFloatTree::m_sentinel) {
        if (key == node->mKey)
            return node;
        parent = node;
        node = key < node->mKey ? node->mLeft : node->mRight;
    }
    return parent;
}

// The node a duplicate would hang from.
static inline EFloatTreeNode *FindParentInline(const EFloatTree *tree, f32 key)
{
    EFloatTreeNode *node = tree->mRoot;
    EFloatTreeNode *parent = 0;
    while (node != &EFloatTree::m_sentinel) {
        parent = node;
        node = key < node->mKey ? node->mLeft : node->mRight;
    }
    return parent;
}

EFloatTreeNode *EFloatTree::Insert(f32 key, u32 value, bool allowDuplicate)
{
    EFloatTreeNode *parent;
    if (allowDuplicate) {
        parent = FindParentInline(this, key);
    } else {
        parent = FindKeyOrParentInline(this, key);
        if (parent && parent->mKey == key)
            return 0;
    }
    return InsertAt(parent, key, value);
}

void EFloatTree::InsertFixup(EFloatTreeNode *node)
{
    while (node != mRoot && node->mParent->mColor == 1) {
        if (node->mParent == node->mParent->mParent->mLeft) {
            EFloatTreeNode *uncle = node->mParent->mParent->mRight;
            if (uncle->mColor == 1) {
                node->mParent->mColor = 0;
                uncle->mColor = 0;
                node->mParent->mParent->mColor = 1;
                node = node->mParent->mParent;
            } else {
                if (node == node->mParent->mRight) {
                    node = node->mParent;
                    RotateLeft(node);
                }
                node->mParent->mColor = 0;
                node->mParent->mParent->mColor = 1;
                RotateRight(node->mParent->mParent);
            }
        } else {
            EFloatTreeNode *uncle = node->mParent->mParent->mLeft;
            if (uncle->mColor == 1) {
                node->mParent->mColor = 0;
                uncle->mColor = 0;
                node->mParent->mParent->mColor = 1;
                node = node->mParent->mParent;
            } else {
                if (node == node->mParent->mLeft) {
                    node = node->mParent;
                    RotateRight(node);
                }
                node->mParent->mColor = 0;
                node->mParent->mParent->mColor = 1;
                RotateLeft(node->mParent->mParent);
            }
        }
    }
    mRoot->mColor = 0;
}

EFloatTreeNode *EFloatTree::InsertAt(EFloatTreeNode *parent, f32 key, u32 value)
{
    EFloatTreeNode *node = new EFloatTreeNode;
    if (!node)
        return 0;
    node->mParent = parent;
    node->mLeft = &m_sentinel;
    node->mRight = &m_sentinel;
    node->mColor = 1;
    node->mKey = key;
    node->mValue = value;
    if (parent) {
        if (key < parent->mKey) {
            parent->mLeft = node;
            mList.InsertBefore(parent, node);
        } else {
            parent->mRight = node;
            mList.InsertAfter(parent, node);
        }
    } else {
        mRoot = node;
        mList.AddHead(node);
    }
    InsertFixup(node);
    return node;
}

void EFloatTree::RemoveFixup(EFloatTreeNode *node)
{
    while (node != mRoot && node->mColor == 0) {
        if (node == node->mParent->mLeft) {
            EFloatTreeNode *sibling = node->mParent->mRight;
            if (sibling->mColor == 1) {
                sibling->mColor = 0;
                node->mParent->mColor = 1;
                RotateLeft(node->mParent);
                sibling = node->mParent->mRight;
            }
            if (sibling->mLeft->mColor == 0 && sibling->mRight->mColor == 0) {
                sibling->mColor = 1;
                node = node->mParent;
            } else {
                if (sibling->mRight->mColor == 0) {
                    sibling->mLeft->mColor = 0;
                    sibling->mColor = 1;
                    RotateRight(sibling);
                    sibling = node->mParent->mRight;
                }
                sibling->mColor = node->mParent->mColor;
                node->mParent->mColor = 0;
                sibling->mRight->mColor = 0;
                RotateLeft(node->mParent);
                node = mRoot;
            }
        } else {
            EFloatTreeNode *sibling = node->mParent->mLeft;
            if (sibling->mColor == 1) {
                sibling->mColor = 0;
                node->mParent->mColor = 1;
                RotateRight(node->mParent);
                sibling = node->mParent->mLeft;
            }
            if (sibling->mRight->mColor == 0 && sibling->mLeft->mColor == 0) {
                sibling->mColor = 1;
                node = node->mParent;
            } else {
                if (sibling->mLeft->mColor == 0) {
                    sibling->mRight->mColor = 0;
                    sibling->mColor = 1;
                    RotateLeft(sibling);
                    sibling = node->mParent->mLeft;
                }
                sibling->mColor = node->mParent->mColor;
                node->mParent->mColor = 0;
                sibling->mLeft->mColor = 0;
                RotateRight(node->mParent);
                node = mRoot;
            }
        }
    }
    node->mColor = 0;
}

void EFloatTree::Remove(EFloatTreeNode *node)
{
    mList.Remove(node);
    EFloatTreeNode *cut;
    if (node->mLeft == &m_sentinel || node->mRight == &m_sentinel) {
        cut = node;
    } else {
        cut = node->mRight;
        while (cut->mLeft != &m_sentinel)
            cut = cut->mLeft;
    }
    EFloatTreeNode *child;
    if (cut->mLeft != &m_sentinel)
        child = cut->mLeft;
    else
        child = cut->mRight;
    child->mParent = cut->mParent;
    if (cut->mParent) {
        if (cut == cut->mParent->mLeft)
            cut->mParent->mLeft = child;
        else
            cut->mParent->mRight = child;
    } else {
        mRoot = child;
    }
    bool moved = cut != node;
    if (moved) {
        node->mKey = cut->mKey;
        node->mValue = cut->mValue;
    }
    if (cut->mColor == 0)
        RemoveFixup(child);
    if (moved) {
        cut->mColor = node->mColor;
        cut->mLeft = node->mLeft;
        if (cut->mLeft != &m_sentinel)
            cut->mLeft->mParent = cut;
        cut->mRight = node->mRight;
        if (cut->mRight != &m_sentinel)
            cut->mRight->mParent = cut;
        cut->mParent = node->mParent;
        if (cut->mParent) {
            if (cut->mParent->mRight == node)
                cut->mParent->mRight = cut;
            else if (cut->mParent->mLeft == node)
                cut->mParent->mLeft = cut;
        }
        if (mRoot == node)
            mRoot = cut;
    }
    delete node;
}

void EFloatTree::RemoveAll()
{
    mList.DeleteAll();
    mRoot = &m_sentinel;
}
