#include "common/EASTLTreeTypes.h"

class Room;

// More of the game's tree copies.
#define TREE_NUKE(KEY, T)                                                                      \
    template <>                                                                                \
    void TREE(KEY, T, less, eastl::allocator, true)::DoNukeSubtree(                            \
        eastl::rbtree_node<eastl::pair<KEY const, T> > *node)                                  \
    {                                                                                          \
        nuke_impl(node);                                                                       \
    }

TREE_NUKE(u32, u32)
TREE_NUKE(int, s16)

typedef TREE(int, cHitControlGroup *, less, eastl::allocator, true) HitGroupTree;
typedef TREE(u16, Room *, less, eastl::allocator, true) RoomTree;

// Inlined into erase, unlike the copy the control groups call.
template <>
inline HitGroupTree::iterator &HitGroupTree::iterator::operator++()
{
    mpNode = (node_type *)eastl::RBTreeIncrement(mpNode);
    return *this;
}

template <>
HitGroupTree::iterator HitGroupTree::find(int const &key)
{
    return find_impl(key);
}

// EASTL's: the whole tree goes at once, and any other range one node at a time.
template <>
HitGroupTree::iterator HitGroupTree::erase(HitGroupTree::iterator first, HitGroupTree::iterator last)
{
    if (first.mpNode != (node_type *)mAnchor.mpNodeLeft || last.mpNode != (node_type *)&mAnchor) {
        while (first.mpNode != last.mpNode)
            first = erase(first);
        return iterator(first.mpNode);
    }
    nuke_impl((node_type *)mAnchor.mpNodeParent);
    DoReset();
    return iterator((node_type *)&mAnchor);
}

// EASTL's: the anchors are inside the trees, so each root's parent pointer has to follow.
template <>
void RoomTree::swap(RoomTree &other)
{
    if (mAllocator == other.mAllocator) {
        eastl::swap(mnSize, other.mnSize);
        eastl::swap(mCompare, other.mCompare);
        if (mAnchor.mpNodeParent && other.mAnchor.mpNodeParent) {
            eastl::swap(mAnchor.mpNodeRight, other.mAnchor.mpNodeRight);
            eastl::swap(mAnchor.mpNodeLeft, other.mAnchor.mpNodeLeft);
            eastl::swap(mAnchor.mpNodeParent, other.mAnchor.mpNodeParent);
            mAnchor.mpNodeParent->mpNodeParent = &mAnchor;
            other.mAnchor.mpNodeParent->mpNodeParent = &other.mAnchor;
        } else if (mAnchor.mpNodeParent) {
            other.mAnchor.mpNodeRight = mAnchor.mpNodeRight;
            other.mAnchor.mpNodeLeft = mAnchor.mpNodeLeft;
            other.mAnchor.mpNodeParent = mAnchor.mpNodeParent;
            other.mAnchor.mpNodeParent->mpNodeParent = &other.mAnchor;
            mAnchor.mpNodeRight = &mAnchor;
            mAnchor.mpNodeLeft = &mAnchor;
            mAnchor.mpNodeParent = 0;
        } else if (other.mAnchor.mpNodeParent) {
            mAnchor.mpNodeRight = other.mAnchor.mpNodeRight;
            mAnchor.mpNodeLeft = other.mAnchor.mpNodeLeft;
            mAnchor.mpNodeParent = other.mAnchor.mpNodeParent;
            mAnchor.mpNodeParent->mpNodeParent = &mAnchor;
            other.mAnchor.mpNodeRight = &other.mAnchor;
            other.mAnchor.mpNodeLeft = &other.mAnchor;
            other.mAnchor.mpNodeParent = 0;
        }
    } else {
        // Never taken, but its tree is the function's stack frame.
        const RoomTree temp(*this);
        *this = other;
        other = temp;
    }
}
