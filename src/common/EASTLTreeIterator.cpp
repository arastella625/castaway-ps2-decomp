#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "common/EASTLTreeTypes.h"

// The out-of-line copies of eastl::rbtree_iterator's members, one set per map. EASTLTree.cpp has
// the post-increments, which inline the copy.
#define ITERATOR_DEFAULT(ITER, KEY, T)                                                         \
    template <>                                                                                \
    ITER(KEY, T)::rbtree_iterator() : mpNode(0)                                                \
    {                                                                                          \
    }

#define ITERATOR_NODE(ITER, KEY, T)                                                            \
    template <>                                                                                \
    ITER(KEY, T)::rbtree_iterator(eastl::rbtree_node<Pair(KEY, T) > const *node) : mpNode((node_type *)node)\
    {                                                                                          \
    }

#define ITERATOR_COPY(ITER, KEY, T)                                                            \
    template <>                                                                                \
    ITER(KEY, T)::rbtree_iterator(Iterator(KEY, T) const &other) : mpNode(other.mpNode)        \
    {                                                                                          \
    }

#define ITERATOR_VALUE(ITER, KEY, T)                                                           \
    template <>                                                                                \
    ITER(KEY, T)::reference ITER(KEY, T)::operator*() const                                    \
    {                                                                                          \
        return mpNode->mValue;                                                                 \
    }

#define ITERATOR_NEXT(ITER, KEY, T)                                                            \
    template <>                                                                                \
    ITER(KEY, T) &ITER(KEY, T)::operator++()                                                   \
    {                                                                                          \
        mpNode = (node_type *)eastl::RBTreeIncrement(mpNode);                                  \
        return *this;                                                                          \
    }

#define ITERATOR_ARROW(ITER, KEY, T)                                                           \
    template <>                                                                                \
    Pair(KEY, T) *ITER(KEY, T)::operator->() const                                             \
    {                                                                                          \
        return &mpNode->mValue;                                                                \
    }

ITERATOR_NODE(Iterator, u32, u32)
ITERATOR_ARROW(Iterator, u32, u32)
ITERATOR_VALUE(Iterator, int, cHitControlGroup *)
ITERATOR_NODE(Iterator, cTrack *, int)
ITERATOR_COPY(Iterator, cTrack *, int)
ITERATOR_VALUE(Iterator, cTrack *, int)
ITERATOR_NEXT(Iterator, cTrack *, int)
ITERATOR_COPY(Iterator, ERSoundEvent *, int)
ITERATOR_NEXT(Iterator, ERSoundEvent *, int)
ITERATOR_NODE(Iterator, ERSoundEvent *, int)
ITERATOR_VALUE(Iterator, ERSoundEvent *, int)
ITERATOR_NODE(Iterator, s16, bool)
ITERATOR_COPY(Iterator, s16, bool)
ITERATOR_VALUE(Iterator, s16, bool)
ITERATOR_DEFAULT(Iterator, CTilePt, DiagonalPair)
ITERATOR_NODE(Iterator, CTilePt, DiagonalPair)
ITERATOR_COPY(Iterator, CTilePt, DiagonalPair)
ITERATOR_NEXT(Iterator, CTilePt, DiagonalPair)
ITERATOR_VALUE(Iterator, CTilePt, DiagonalPair)
ITERATOR_NODE(Iterator, int, s16)
ITERATOR_COPY(Iterator, int, s16)
ITERATOR_VALUE(Iterator, int, s16)
ITERATOR_NODE(Iterator, int, int)
ITERATOR_COPY(Iterator, int, int)
ITERATOR_VALUE(Iterator, int, int)
ITERATOR_DEFAULT(Iterator, u32, NamespaceSelector)
ITERATOR_NODE(Iterator, u32, NamespaceSelector)
ITERATOR_COPY(Iterator, u32, NamespaceSelector)
ITERATOR_VALUE(Iterator, u32, NamespaceSelector)
ITERATOR_DEFAULT(ConstIterator, ResFilePtr, FileRec)
ITERATOR_NODE(Iterator, ResFilePtr, FileRec)
ITERATOR_COPY(Iterator, ResFilePtr, FileRec)
ITERATOR_NEXT(Iterator, ResFilePtr, FileRec)
ITERATOR_VALUE(Iterator, ResFilePtr, FileRec)
ITERATOR_NODE(Iterator, ERModel *, model_dat)
ITERATOR_COPY(Iterator, ERModel *, model_dat)
ITERATOR_NEXT(Iterator, ERModel *, model_dat)
ITERATOR_VALUE(Iterator, ERModel *, model_dat)
ITERATOR_ARROW(Iterator, ERModel *, model_dat)
ITERATOR_DEFAULT(Iterator, ERModel *, model_dat)
ITERATOR_COPY(ConstIterator, ResFilePtr, FileRec)
ITERATOR_VALUE(ConstIterator, ResFilePtr, FileRec)
ITERATOR_NEXT(ConstIterator, ResFilePtr, FileRec)
ITERATOR_COPY(ConstIterator, int, int)
ITERATOR_NEXT(ConstIterator, int, int)
ITERATOR_VALUE(ConstIterator, int, int)
