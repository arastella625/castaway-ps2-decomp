#include "base/core/EStringTree.h"

EStringTree::EStringTree()
{
    mRoot = &m_sentinel;
}

EStringTreeNode *EStringTree::Find(const char *key, u32 *value) const
{
    EStringTreeNode *node = mRoot;
    while (node != &m_sentinel) {
        if (node->mKey.Compare(key) == 0) {
            if (value)
                *value = node->mValue;
            return node;
        }
        node = node->mKey.Compare(key) > 0 ? node->mLeft : node->mRight;
    }
    return 0;
}

void EStringTree::RemoveAll()
{
    EStringTreeNode *node = mList.Tail();
    while (node) {
        EStringTreeNode *last = node->mLast;
        delete node;
        node = last;
    }
    mList.RemoveAll();
    mRoot = &m_sentinel;
}
