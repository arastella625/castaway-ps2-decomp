#ifndef COMMON_EASTLTREE_H
#define COMMON_EASTLTREE_H

#include "common/eastl.h"

// eastl::rbtree's out-of-line members (EASTL 1.03), the tree under map and multimap. As with
// EASTLVector.h, each of the game's copies is an explicit specialization that calls the body
// here. The type names are the Wii's.
namespace eastl {

enum RBTreeSide {
    kRBTreeSideLeft = 0,
    kRBTreeSideRight = 1
};

rbtree_node_base *RBTreeIncrement(const rbtree_node_base *node); // 0x46BDF8
rbtree_node_base *RBTreeDecrement(const rbtree_node_base *node); // 0x46BE68
void RBTreeInsert(rbtree_node_base *node, rbtree_node_base *parent, rbtree_node_base *anchor,
                  RBTreeSide side); // 0x46B658

template <class T, T v>
struct integral_constant {
};
typedef integral_constant<bool, true> true_type;
typedef integral_constant<bool, false> false_type;

template <class Pair>
struct use_first {
};

template <class T>
struct greater {
};

template <class T>
inline bool rbtree_compare(const less<T> &, const T &a, const T &b)
{
    return a < b;
}

template <class T>
inline bool rbtree_compare(const greater<T> &, const T &a, const T &b)
{
    return a > b;
}

// EASTLTreeIterator.cpp defines the out-of-line copies instead.
#ifndef EASTL_TREE_ITERATOR_OUT_OF_LINE
template <class T, class Pointer, class Reference>
inline rbtree_iterator<T, Pointer, Reference>::rbtree_iterator(const node_type *node)
    : mpNode((node_type *)node)
{
}
#endif

// Wii: fixed_node_pool, a free list instead of a heap.
template <int size, int count, int alignment, int offset, int overflow>
struct fixed_node_pool {
    struct Link {
        Link *mpNext;
    };
    Link *mpHead; // 0x00

    void *allocate(unsigned int)
    {
        Link *link = mpHead;
        if (link) {
            mpHead = link->mpNext;
            return link;
        }
        return 0;
    }
    void deallocate(void *p)
    {
        ((Link *)p)->mpNext = mpHead;
        mpHead = (Link *)p;
    }
};

template <class Key, class Value, class Compare, class Allocator, class ExtractKey, bool isMap,
          bool hasUniqueKeys>
class rbtree {
public:
    typedef rbtree_node<Value> node_type;
    typedef rbtree_iterator<Value, Value *, Value &> iterator;

    // EASTL: pair<iterator, bool>.
    struct insert_result {
        iterator first;
        bool second;

        insert_result(const iterator &i, bool inserted) : first(i), second(inserted) {}
    };

    Compare mCompare;         // 0x00
    rbtree_node_base mAnchor; // 0x04
    unsigned int mnSize;      // 0x14
    Allocator mAllocator;     // 0x18

    // unique keys
    insert_result DoInsertValue(const Value &value, true_type);
    iterator DoInsertValue(iterator position, const Value &value, true_type);
    // keys that may repeat
    iterator DoInsertValue(const Value &value, false_type);
    iterator DoInsertValueImpl(node_type *parent, const Value &value, bool forceToLeft);

    iterator insert(iterator position, const Value &value);
    iterator find(const Key &key);
    iterator lower_bound(const Key &key);
    iterator upper_bound(const Key &key);
    void DoNukeSubtree(node_type *node);

    node_type *DoCreateNode(const Value &value)
    {
        node_type *const node = (node_type *)mAllocator.allocate(sizeof(node_type));
        ::new (&node->mValue) Value(value);
        return node;
    }

    bool Less(const Key &a, const Key &b) { return rbtree_compare(mCompare, a, b); }

    inline iterator insert_impl(node_type *parent, const Value &value, bool forceToLeft)
    {
        RBTreeSide side;
        if (forceToLeft || parent == (node_type *)&mAnchor || Less(value.first, parent->mValue.first))
            side = kRBTreeSideLeft;
        else
            side = kRBTreeSideRight;
        node_type *const node = DoCreateNode(value);
        RBTreeInsert(node, parent, &mAnchor, side);
        mnSize++;
        return iterator(node);
    }

    inline insert_result insert_unique(const Value &value)
    {
        node_type *current = (node_type *)mAnchor.mpNodeParent;
        node_type *lowerBound = (node_type *)&mAnchor;
        bool valueLessThanNode = true;
        while (current) {
            valueLessThanNode = Less(value.first, current->mValue.first);
            lowerBound = current;
            if (valueLessThanNode)
                current = (node_type *)current->mpNodeLeft;
            else
                current = (node_type *)current->mpNodeRight;
        }
        node_type *const parent = lowerBound;
        if (valueLessThanNode) {
            if (lowerBound != (node_type *)mAnchor.mpNodeLeft) {
                lowerBound = (node_type *)RBTreeDecrement(lowerBound);
            } else {
                const iterator result(DoInsertValueImpl(lowerBound, value, false));
                return insert_result(result, true);
            }
        }
        if (Less(lowerBound->mValue.first, value.first)) {
            const iterator result(DoInsertValueImpl(parent, value, false));
            return insert_result(result, true);
        }
        return insert_result(iterator(lowerBound), false);
    }

    inline iterator insert_hint(iterator &position, const Value &value)
    {
        if (position.mpNode != mAnchor.mpNodeRight && position.mpNode != &mAnchor) {
            iterator next(position);
            next.mpNode = (node_type *)RBTreeIncrement(next.mpNode);
            if (Less(position.mpNode->mValue.first, value.first)) {
                if (Less(value.first, next.mpNode->mValue.first)) {
                    if (position.mpNode->mpNodeRight)
                        return DoInsertValueImpl(next.mpNode, value, true);
                    return DoInsertValueImpl(position.mpNode, value, false);
                }
            }
            return DoInsertValue(value, true_type()).first;
        }
        if (mnSize && Less(((node_type *)mAnchor.mpNodeRight)->mValue.first, value.first))
            return DoInsertValueImpl((node_type *)mAnchor.mpNodeRight, value, false);
        return DoInsertValue(value, true_type()).first;
    }

    inline iterator find_impl(const Key &key)
    {
        node_type *current = (node_type *)mAnchor.mpNodeParent;
        node_type *rangeEnd = (node_type *)&mAnchor;
        while (current) {
            if (!Less(current->mValue.first, key)) {
                rangeEnd = current;
                current = (node_type *)current->mpNodeLeft;
            } else {
                current = (node_type *)current->mpNodeRight;
            }
        }
        if (rangeEnd != (node_type *)&mAnchor && !Less(key, rangeEnd->mValue.first))
            return iterator(rangeEnd);
        return iterator((node_type *)&mAnchor);
    }

    inline iterator lower_bound_impl(const Key &key)
    {
        node_type *current = (node_type *)mAnchor.mpNodeParent;
        node_type *rangeEnd = (node_type *)&mAnchor;
        while (current) {
            if (!Less(current->mValue.first, key)) {
                rangeEnd = current;
                current = (node_type *)current->mpNodeLeft;
            } else {
                current = (node_type *)current->mpNodeRight;
            }
        }
        return iterator(rangeEnd);
    }

    inline iterator upper_bound_impl(const Key &key)
    {
        node_type *current = (node_type *)mAnchor.mpNodeParent;
        node_type *rangeEnd = (node_type *)&mAnchor;
        while (current) {
            if (Less(key, current->mValue.first)) {
                rangeEnd = current;
                current = (node_type *)current->mpNodeLeft;
            } else {
                current = (node_type *)current->mpNodeRight;
            }
        }
        return iterator(rangeEnd);
    }

    // Wii: DoFreeNode.
    inline void free_node(node_type *node)
    {
        node->~node_type();
        mAllocator.deallocate(node);
    }

    inline void nuke_impl(node_type *node)
    {
        while (node) {
            DoNukeSubtree((node_type *)node->mpNodeRight);
            node_type *const left = (node_type *)node->mpNodeLeft;
            free_node(node);
            node = left;
        }
    }

    inline iterator insert_multi(const Value &value)
    {
        node_type *current = (node_type *)mAnchor.mpNodeParent;
        node_type *rangeEnd = (node_type *)&mAnchor;
        while (current) {
            rangeEnd = current;
            if (Less(value.first, current->mValue.first))
                current = (node_type *)current->mpNodeLeft;
            else
                current = (node_type *)current->mpNodeRight;
        }
        return insert_impl(rangeEnd, value, false);
    }
};

}  // namespace eastl

#endif
