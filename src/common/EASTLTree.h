#ifndef COMMON_EASTLTREE_H
#define COMMON_EASTLTREE_H

#include "common/eastl.h"

// For the files that hold eastl::rbtree's out-of-line members (the class is in eastl.h). As with
// EASTLVector.h, each of the game's copies is an explicit specialization that calls the body
// here. The type names are the Wii's.
namespace eastl {

// EASTLTreeIterator.cpp defines the out-of-line copies instead.
#ifndef EASTL_TREE_ITERATOR_OUT_OF_LINE
template <class T, class Pointer, class Reference>
inline rbtree_iterator<T, Pointer, Reference>::rbtree_iterator(const node_type *node)
    : mpNode((node_type *)node)
{
}
#endif

}  // namespace eastl

#endif
