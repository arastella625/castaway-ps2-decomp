#include "common/EASTLTreeTypes.h"

#define TREE_IMPL(KEY, T, COMPARE, ALLOCATOR, UNIQUE)                                          \
    template <>                                                                                \
    TREE(KEY, T, COMPARE, ALLOCATOR, UNIQUE)::iterator                                         \
    TREE(KEY, T, COMPARE, ALLOCATOR, UNIQUE)::DoInsertValueImpl(                               \
        eastl::rbtree_node<eastl::pair<KEY const, T> > *parent,                                \
        eastl::pair<KEY const, T> const &value, bool forceToLeft)                              \
    {                                                                                          \
        return insert_impl(parent, value, forceToLeft);                                        \
    }

#define TREE_INLINE_IMPL(KEY, T, COMPARE, ALLOCATOR, UNIQUE)                                   \
    template <>                                                                                \
    inline TREE(KEY, T, COMPARE, ALLOCATOR, UNIQUE)::iterator                                  \
    TREE(KEY, T, COMPARE, ALLOCATOR, UNIQUE)::DoInsertValueImpl(                               \
        eastl::rbtree_node<eastl::pair<KEY const, T> > *parent,                                \
        eastl::pair<KEY const, T> const &value, bool forceToLeft)                              \
    {                                                                                          \
        return insert_impl(parent, value, forceToLeft);                                        \
    }

#define TREE_UNIQUE(KEY, T, COMPARE, ALLOCATOR)                                                \
    template <>                                                                                \
    TREE(KEY, T, COMPARE, ALLOCATOR, true)::insert_result                                      \
    TREE(KEY, T, COMPARE, ALLOCATOR, true)::DoInsertValue(                                     \
        eastl::pair<KEY const, T> const &value, eastl::true_type)                              \
    {                                                                                          \
        return insert_unique(value);                                                           \
    }

#define TREE_HINT(KEY, T, COMPARE, ALLOCATOR)                                                  \
    template <>                                                                                \
    TREE(KEY, T, COMPARE, ALLOCATOR, true)::iterator                                           \
    TREE(KEY, T, COMPARE, ALLOCATOR, true)::DoInsertValue(                                     \
        TREE(KEY, T, COMPARE, ALLOCATOR, true)::iterator position,                             \
        eastl::pair<KEY const, T> const &value, eastl::true_type)                              \
    {                                                                                          \
        return insert_hint(position, value);                                                   \
    }

#define TREE_MULTI(KEY, T, COMPARE, ALLOCATOR)                                                 \
    template <>                                                                                \
    TREE(KEY, T, COMPARE, ALLOCATOR, false)::iterator                                          \
    TREE(KEY, T, COMPARE, ALLOCATOR, false)::DoInsertValue(                                    \
        eastl::pair<KEY const, T> const &value, eastl::false_type)                             \
    {                                                                                          \
        return insert_multi(value);                                                            \
    }

#define TREE_MEMBER(KEY, T, COMPARE, ALLOCATOR, UNIQUE, NAME, BODY)                   \
    template <>                                                                                \
    TREE(KEY, T, COMPARE, ALLOCATOR, UNIQUE)::iterator                                         \
    TREE(KEY, T, COMPARE, ALLOCATOR, UNIQUE)::NAME(KEY const &key)                             \
    {                                                                                          \
        return BODY(key);                                                                      \
    }
#define TREE_FIND(K, T, C, A, U) TREE_MEMBER(K, T, C, A, U, find, find_impl)
#define TREE_LOWER(K, T, C, A, U) TREE_MEMBER(K, T, C, A, U, lower_bound, lower_bound_impl)
#define TREE_UPPER(K, T, C, A, U) TREE_MEMBER(K, T, C, A, U, upper_bound, upper_bound_impl)

#define TREE_INSERT(KEY, T, COMPARE, ALLOCATOR)                                                \
    template <>                                                                                \
    TREE(KEY, T, COMPARE, ALLOCATOR, true)::iterator                                           \
    TREE(KEY, T, COMPARE, ALLOCATOR, true)::insert(                                            \
        TREE(KEY, T, COMPARE, ALLOCATOR, true)::iterator position,                             \
        eastl::pair<KEY const, T> const &value)                                                \
    {                                                                                          \
        return DoInsertValue(position, value, eastl::true_type());                             \
    }

#define TREE_NUKE(KEY, T, COMPARE, ALLOCATOR, UNIQUE)                                          \
    template <>                                                                                \
    void TREE(KEY, T, COMPARE, ALLOCATOR, UNIQUE)::DoNukeSubtree(                              \
        eastl::rbtree_node<eastl::pair<KEY const, T> > *node)                                  \
    {                                                                                          \
        nuke_impl(node);                                                                       \
    }

TREE_INLINE_IMPL(int, cHitControlGroup *, less, eastl::allocator, true)
TREE_UNIQUE(int, cHitControlGroup *, less, eastl::allocator)
TREE_HINT(int, cHitControlGroup *, less, eastl::allocator)
TREE_INLINE_IMPL(cTrack *, int, less, eastl::allocator, true)
TREE_UNIQUE(cTrack *, int, less, eastl::allocator)
TREE_HINT(cTrack *, int, less, eastl::allocator)
TREE_IMPL(s16, bool, less, eastl::allocator, true)
TREE_UNIQUE(s16, bool, less, eastl::allocator)
TREE_HINT(s16, bool, less, eastl::allocator)
TREE_IMPL(s16, bool, less, ShortBoolPool, true)
TREE_UNIQUE(s16, bool, less, ShortBoolPool)
TREE_HINT(s16, bool, less, ShortBoolPool)
TREE_IMPL(u16, Room *, less, eastl::allocator, true)
TREE_UNIQUE(u16, Room *, less, eastl::allocator)
TREE_INLINE_IMPL(int, int, less, eastl::allocator, true)
TREE_UNIQUE(int, int, less, eastl::allocator)
TREE_HINT(int, int, less, eastl::allocator)
TREE_INLINE_IMPL(int, s16, less, eastl::allocator, true)
TREE_UNIQUE(int, s16, less, eastl::allocator)
TREE_HINT(int, s16, less, eastl::allocator)
TREE_MULTI(ERSoundEvent *, int, less, eastl::allocator)
TREE_MULTI(int, int, greater, eastl::allocator)
TREE_IMPL(CTilePt, DiagonalPair, less, eastl::allocator, true)
TREE_UNIQUE(CTilePt, DiagonalPair, less, eastl::allocator)
TREE_IMPL(u32, NamespaceSelector, less, eastl::allocator, true)
TREE_UNIQUE(u32, NamespaceSelector, less, eastl::allocator)
TREE_HINT(u32, NamespaceSelector, less, eastl::allocator)
TREE_INLINE_IMPL(ResFilePtr, FileRec, less, eastl::allocator, true)
TREE_UNIQUE(ResFilePtr, FileRec, less, eastl::allocator)
TREE_HINT(ResFilePtr, FileRec, less, eastl::allocator)
TREE_INLINE_IMPL(ERModel *, model_dat, less, eastl::allocator, true)
TREE_UNIQUE(ERModel *, model_dat, less, eastl::allocator)
TREE_HINT(ERModel *, model_dat, less, eastl::allocator)

TREE_NUKE(int, cHitControlGroup *, less, eastl::allocator, true)
TREE_LOWER(int, cHitControlGroup *, less, eastl::allocator, true)
TREE_INSERT(int, cHitControlGroup *, less, eastl::allocator)
TREE_NUKE(cTrack *, int, less, eastl::allocator, true)
TREE_LOWER(cTrack *, int, less, eastl::allocator, true)
TREE_INSERT(cTrack *, int, less, eastl::allocator)
TREE_FIND(cTrack *, int, less, eastl::allocator, true)
TREE_NUKE(ERSoundEvent *, int, less, eastl::allocator, false)
TREE_LOWER(ERSoundEvent *, int, less, eastl::allocator, false)
TREE_UPPER(ERSoundEvent *, int, less, eastl::allocator, false)
TREE_NUKE(s16, bool, less, eastl::allocator, true)
TREE_FIND(s16, bool, less, eastl::allocator, true)
TREE_LOWER(s16, bool, less, eastl::allocator, true)
TREE_INSERT(s16, bool, less, eastl::allocator)
TREE_NUKE(s16, bool, less, ShortBoolPool, true)
TREE_LOWER(s16, bool, less, ShortBoolPool, true)
TREE_INSERT(s16, bool, less, ShortBoolPool)
TREE_FIND(s16, bool, less, ShortBoolPool, true)
TREE_NUKE(u16, Room *, less, eastl::allocator, true)
TREE_NUKE(CTilePt, DiagonalPair, less, eastl::allocator, true)
TREE_FIND(CTilePt, DiagonalPair, less, eastl::allocator, true)
TREE_LOWER(int, s16, less, eastl::allocator, true)
TREE_INSERT(int, s16, less, eastl::allocator)
TREE_NUKE(int, int, less, eastl::allocator, true)
TREE_FIND(int, int, less, eastl::allocator, true)
TREE_LOWER(int, int, less, eastl::allocator, true)
TREE_INSERT(int, int, less, eastl::allocator)
TREE_NUKE(u32, NamespaceSelector, less, eastl::allocator, true)
TREE_FIND(u32, NamespaceSelector, less, eastl::allocator, true)
TREE_LOWER(u32, NamespaceSelector, less, eastl::allocator, true)
TREE_INSERT(u32, NamespaceSelector, less, eastl::allocator)
TREE_NUKE(ResFilePtr, FileRec, less, eastl::allocator, true)
TREE_FIND(ResFilePtr, FileRec, less, eastl::allocator, true)
TREE_LOWER(ResFilePtr, FileRec, less, eastl::allocator, true)
TREE_INSERT(ResFilePtr, FileRec, less, eastl::allocator)
TREE_NUKE(ERModel *, model_dat, less, eastl::allocator, true)
TREE_LOWER(ERModel *, model_dat, less, eastl::allocator, true)
TREE_INSERT(ERModel *, model_dat, less, eastl::allocator)
TREE_NUKE(int, int, greater, eastl::allocator, false)
TREE_NUKE(u32, iResFile *, less, eastl::allocator, true)

#define ITERATOR_POST(ITER, KEY, T)                                                            \
    template <>                                                                                \
    ITER(KEY, T) ITER(KEY, T)::operator++(int)                                                 \
    {                                                                                          \
        ITER(KEY, T) temp(*this);                                                              \
        mpNode = (node_type *)eastl::RBTreeIncrement(mpNode);                                  \
        return temp;                                                                           \
    }

ITERATOR_POST(Iterator, int, cHitControlGroup *)
ITERATOR_POST(Iterator, cTrack *, int)
ITERATOR_POST(Iterator, ERSoundEvent *, int)
