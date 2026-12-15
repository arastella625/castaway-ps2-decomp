#include "base/core/ERedBlackTree.h"

ERedBlackTree::ERedBlackTree()
{
    mRoot = &m_sentinel;
}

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

u32 &ERedBlackTree::operator[](u32 key)
{
    ERedBlackTreeNode *node = FindKeyOrParent(key);
    if (node && node->mKey == key)
        return node->mValue;
    return InsertAt(node, key, 0)->mValue;
}

ERedBlackTreeNode *ERedBlackTree::FindKeyOrParent(u32 key) const
{
    return FindKeyOrParentInline(this, key);
}

ERedBlackTreeNode *ERedBlackTree::SetValue(u32 key, u32 value)
{
    return SetValueInline(this, key, value);
}

ERedBlackTreeNode *ERedBlackTree::Insert(u32 key, u32 value, bool allowDuplicate)
{
    return InsertInline(this, key, value, allowDuplicate);
}

void ERedBlackTree::InsertFixup(ERedBlackTreeNode *node)
{
    while (node != mRoot && node->mParent->mColor == 1) {
        if (node->mParent == node->mParent->mParent->mLeft) {
            ERedBlackTreeNode *uncle = node->mParent->mParent->mRight;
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
            ERedBlackTreeNode *uncle = node->mParent->mParent->mLeft;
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

// Hangs a new node from the one FindKeyOrParent found, and puts it beside that one in the list.
ERedBlackTreeNode *ERedBlackTree::InsertAt(ERedBlackTreeNode *parent, u32 key, u32 value)
{
    ERedBlackTreeNode *node = new ERedBlackTreeNode;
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

void ERedBlackTree::RemoveFixup(ERedBlackTreeNode *node)
{
    while (node != mRoot && node->mColor == 0) {
        if (node == node->mParent->mLeft) {
            ERedBlackTreeNode *sibling = node->mParent->mRight;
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
            ERedBlackTreeNode *sibling = node->mParent->mLeft;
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

bool ERedBlackTree::Remove(u32 key)
{
    ERedBlackTreeNode *node = Find(key, 0);
    bool found;
    if (!node) {
        found = false;
    } else {
        Remove(node);
        found = true;
    }
    return found;
}

// The textbook delete: a node with two children gives its place in the tree to the next one in
// order, which is cut out instead.
void ERedBlackTree::Remove(ERedBlackTreeNode *node)
{
    mList.Remove(node);
    ERedBlackTreeNode *cut;
    if (node->mLeft == &m_sentinel || node->mRight == &m_sentinel) {
        cut = node;
    } else {
        cut = node->mRight;
        while (cut->mLeft != &m_sentinel)
            cut = cut->mLeft;
    }
    ERedBlackTreeNode *child;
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

ERedBlackTreeNode *ERedBlackTree::Find(u32 key, u32 *value) const
{
    ERedBlackTreeNode *node = mRoot;
    while (node != &m_sentinel) {
        if (key == node->mKey) {
            if (value)
                *value = node->mValue;
            return node;
        }
        node = key < node->mKey ? node->mLeft : node->mRight;
    }
    return 0;
}

void ERedBlackTree::RemoveAll()
{
    mList.DeleteAll();
    mRoot = &m_sentinel;
}

int ERedBlackTree::GetSize() const
{
    return mList.GetSize();
}

ERedBlackTree &ERedBlackTree::operator=(const ERedBlackTree &other)
{
    mList.DeleteAll();
    mRoot = &m_sentinel;
    SetValues(other, true);
    return *this;
}

void ERedBlackTree::SetValues(const ERedBlackTree &other, bool allowDuplicate)
{
    for (ERedBlackTreeNode *node = other.mList.Head(); node; node = node->mNext) {
        u32 key = node->mKey;
        u32 value = node->mValue;
        if (allowDuplicate)
            InsertInline(this, key, value, true);
        else
            SetValueInline(this, key, value);
    }
}
