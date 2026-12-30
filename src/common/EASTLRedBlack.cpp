#include "common/eastl.h"

// EASTL's red-black tree, the part all the maps and sets share. The names are the library's; the
// file is ours. The anchor's parent is the root, its left the first node and its right the last.
namespace eastl {

enum RBTreeColor {
    kRBTreeColorRed,
    kRBTreeColorBlack
};

rbtree_node_base *RBTreeIncrement(const rbtree_node_base *node)
{
    if (node->mpNodeRight) {
        node = node->mpNodeRight;
        while (node->mpNodeLeft)
            node = node->mpNodeLeft;
    } else {
        rbtree_node_base *parent = node->mpNodeParent;
        while (node == parent->mpNodeRight) {
            node = parent;
            parent = parent->mpNodeParent;
        }
        if (node->mpNodeRight != parent)
            node = parent;
    }
    return const_cast<rbtree_node_base *>(node);
}

// The end is the anchor, red and its own grandparent; before it comes the last node.
rbtree_node_base *RBTreeDecrement(const rbtree_node_base *node)
{
    if (node->mpNodeParent->mpNodeParent == node && node->mColor == kRBTreeColorRed)
        return node->mpNodeRight;
    if (node->mpNodeLeft) {
        rbtree_node_base *last = node->mpNodeLeft;
        while (last->mpNodeRight)
            last = last->mpNodeRight;
        return last;
    }
    rbtree_node_base *parent = node->mpNodeParent;
    while (node == parent->mpNodeLeft) {
        node = parent;
        parent = parent->mpNodeParent;
    }
    return parent;
}

static inline rbtree_node_base *RBTreeGetMinChild(rbtree_node_base *node)
{
    while (node->mpNodeLeft)
        node = node->mpNodeLeft;
    return node;
}

static inline rbtree_node_base *RBTreeGetMaxChild(rbtree_node_base *node)
{
    while (node->mpNodeRight)
        node = node->mpNodeRight;
    return node;
}

static inline rbtree_node_base *RBTreeRotateLeft(rbtree_node_base *node, rbtree_node_base *root)
{
    rbtree_node_base *const other = node->mpNodeRight;

    node->mpNodeRight = other->mpNodeLeft;
    if (other->mpNodeLeft)
        other->mpNodeLeft->mpNodeParent = node;
    other->mpNodeParent = node->mpNodeParent;

    if (node == root)
        root = other;
    else if (node == node->mpNodeParent->mpNodeLeft)
        node->mpNodeParent->mpNodeLeft = other;
    else
        node->mpNodeParent->mpNodeRight = other;

    other->mpNodeLeft = node;
    node->mpNodeParent = other;
    return root;
}

static inline rbtree_node_base *RBTreeRotateRight(rbtree_node_base *node, rbtree_node_base *root)
{
    rbtree_node_base *const other = node->mpNodeLeft;

    node->mpNodeLeft = other->mpNodeRight;
    if (other->mpNodeRight)
        other->mpNodeRight->mpNodeParent = node;
    other->mpNodeParent = node->mpNodeParent;

    if (node == root)
        root = other;
    else if (node == node->mpNodeParent->mpNodeRight)
        node->mpNodeParent->mpNodeRight = other;
    else
        node->mpNodeParent->mpNodeLeft = other;

    other->mpNodeRight = node;
    node->mpNodeParent = other;
    return root;
}

void RBTreeInsert(rbtree_node_base *node, rbtree_node_base *parent, rbtree_node_base *anchor,
                  RBTreeSide side)
{
    rbtree_node_base *&root = anchor->mpNodeParent;

    node->mpNodeParent = parent;
    node->mpNodeRight = 0;
    node->mpNodeLeft = 0;
    node->mColor = kRBTreeColorRed;

    if (side == kRBTreeSideLeft) {
        parent->mpNodeLeft = node;
        if (parent == anchor) {
            anchor->mpNodeParent = node;
            anchor->mpNodeRight = node;
        } else if (parent == anchor->mpNodeLeft) {
            anchor->mpNodeLeft = node;
        }
    } else {
        parent->mpNodeRight = node;
        if (parent == anchor->mpNodeRight)
            anchor->mpNodeRight = node;
    }

    while (node != root && node->mpNodeParent->mColor == kRBTreeColorRed) {
        rbtree_node_base *const parent = node->mpNodeParent;
        rbtree_node_base *const grandparent = parent->mpNodeParent;
        if (parent == grandparent->mpNodeLeft) {
            rbtree_node_base *const uncle = grandparent->mpNodeRight;
            if (uncle && uncle->mColor == kRBTreeColorRed) {
                parent->mColor = kRBTreeColorBlack;
                uncle->mColor = kRBTreeColorBlack;
                grandparent->mColor = kRBTreeColorRed;
                node = grandparent;
            } else {
                if (node == node->mpNodeParent->mpNodeRight) {
                    node = node->mpNodeParent;
                    root = RBTreeRotateLeft(node, root);
                }
                node->mpNodeParent->mColor = kRBTreeColorBlack;
                grandparent->mColor = kRBTreeColorRed;
                root = RBTreeRotateRight(grandparent, root);
            }
        } else {
            rbtree_node_base *const uncle = grandparent->mpNodeLeft;
            if (uncle && uncle->mColor == kRBTreeColorRed) {
                parent->mColor = kRBTreeColorBlack;
                uncle->mColor = kRBTreeColorBlack;
                grandparent->mColor = kRBTreeColorRed;
                node = grandparent;
            } else {
                if (node == node->mpNodeParent->mpNodeLeft) {
                    node = node->mpNodeParent;
                    root = RBTreeRotateRight(node, root);
                }
                node->mpNodeParent->mColor = kRBTreeColorBlack;
                grandparent->mColor = kRBTreeColorRed;
                root = RBTreeRotateLeft(grandparent, root);
            }
        }
    }
    root->mColor = kRBTreeColorBlack;
}

void RBTreeErase(rbtree_node_base *node, rbtree_node_base *anchor)
{
    rbtree_node_base *&root = anchor->mpNodeParent;
    rbtree_node_base *&leftmost = anchor->mpNodeLeft;
    rbtree_node_base *&rightmost = anchor->mpNodeRight;
    rbtree_node_base *successor = node;
    rbtree_node_base *child;
    rbtree_node_base *childParent;

    if (!successor->mpNodeLeft) {
        child = successor->mpNodeRight;
    } else if (!successor->mpNodeRight) {
        child = successor->mpNodeLeft;
    } else {
        successor = successor->mpNodeRight;
        while (successor->mpNodeLeft)
            successor = successor->mpNodeLeft;
        child = successor->mpNodeRight;
    }

    if (successor == node) {
        childParent = successor->mpNodeParent;
        if (child)
            child->mpNodeParent = successor->mpNodeParent;
        if (node == root)
            root = child;
        else if (node == node->mpNodeParent->mpNodeLeft)
            node->mpNodeParent->mpNodeLeft = child;
        else
            node->mpNodeParent->mpNodeRight = child;
        if (node == leftmost) {
            if (node->mpNodeRight)
                leftmost = RBTreeGetMinChild(child);
            else
                leftmost = node->mpNodeParent;
        }
        if (node == rightmost) {
            if (node->mpNodeLeft)
                rightmost = RBTreeGetMaxChild(child);
            else
                rightmost = node->mpNodeParent;
        }
    } else {
        node->mpNodeLeft->mpNodeParent = successor;
        successor->mpNodeLeft = node->mpNodeLeft;
        if (successor == node->mpNodeRight) {
            childParent = successor;
        } else {
            childParent = successor->mpNodeParent;
            if (child)
                child->mpNodeParent = childParent;
            childParent->mpNodeLeft = child;
            successor->mpNodeRight = node->mpNodeRight;
            node->mpNodeRight->mpNodeParent = successor;
        }
        if (node == root)
            root = successor;
        else if (node == node->mpNodeParent->mpNodeLeft)
            node->mpNodeParent->mpNodeLeft = successor;
        else
            node->mpNodeParent->mpNodeRight = successor;
        successor->mpNodeParent = node->mpNodeParent;
        eastl::swap(successor->mColor, node->mColor);
    }

    if (node->mColor == kRBTreeColorBlack) {
        while (child != root && (!child || child->mColor == kRBTreeColorBlack)) {
            if (child == childParent->mpNodeLeft) {
                rbtree_node_base *sibling = childParent->mpNodeRight;
                if (sibling->mColor == kRBTreeColorRed) {
                    sibling->mColor = kRBTreeColorBlack;
                    childParent->mColor = kRBTreeColorRed;
                    root = RBTreeRotateLeft(childParent, root);
                    sibling = childParent->mpNodeRight;
                }
                if ((!sibling->mpNodeLeft || sibling->mpNodeLeft->mColor == kRBTreeColorBlack) &&
                    (!sibling->mpNodeRight || sibling->mpNodeRight->mColor == kRBTreeColorBlack)) {
                    sibling->mColor = kRBTreeColorRed;
                    child = childParent;
                    childParent = childParent->mpNodeParent;
                } else {
                    if (!sibling->mpNodeRight || sibling->mpNodeRight->mColor == kRBTreeColorBlack) {
                        sibling->mpNodeLeft->mColor = kRBTreeColorBlack;
                        sibling->mColor = kRBTreeColorRed;
                        root = RBTreeRotateRight(sibling, root);
                        sibling = childParent->mpNodeRight;
                    }
                    sibling->mColor = childParent->mColor;
                    childParent->mColor = kRBTreeColorBlack;
                    if (sibling->mpNodeRight)
                        sibling->mpNodeRight->mColor = kRBTreeColorBlack;
                    root = RBTreeRotateLeft(childParent, root);
                    break;
                }
            } else {
                rbtree_node_base *sibling = childParent->mpNodeLeft;
                if (sibling->mColor == kRBTreeColorRed) {
                    sibling->mColor = kRBTreeColorBlack;
                    childParent->mColor = kRBTreeColorRed;
                    root = RBTreeRotateRight(childParent, root);
                    sibling = childParent->mpNodeLeft;
                }
                if ((!sibling->mpNodeRight || sibling->mpNodeRight->mColor == kRBTreeColorBlack) &&
                    (!sibling->mpNodeLeft || sibling->mpNodeLeft->mColor == kRBTreeColorBlack)) {
                    sibling->mColor = kRBTreeColorRed;
                    child = childParent;
                    childParent = childParent->mpNodeParent;
                } else {
                    if (!sibling->mpNodeLeft || sibling->mpNodeLeft->mColor == kRBTreeColorBlack) {
                        sibling->mpNodeRight->mColor = kRBTreeColorBlack;
                        sibling->mColor = kRBTreeColorRed;
                        root = RBTreeRotateLeft(sibling, root);
                        sibling = childParent->mpNodeLeft;
                    }
                    sibling->mColor = childParent->mColor;
                    childParent->mColor = kRBTreeColorBlack;
                    if (sibling->mpNodeLeft)
                        sibling->mpNodeLeft->mColor = kRBTreeColorBlack;
                    root = RBTreeRotateRight(childParent, root);
                    break;
                }
            }
        }
        if (child)
            child->mColor = kRBTreeColorBlack;
    }
}

} // namespace eastl
