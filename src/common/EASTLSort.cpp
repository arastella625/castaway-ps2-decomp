#include "common/eastl_sort.h"

// eastl::sort for the motives' numbers, which cXObject::TryFind5WorstMotives sorts. Written as
// specializations, like the vectors in EASTLVector.cpp, so that they aren't link-once sections.
typedef bool (*IntCompare)(int, int);

namespace eastl {

template <>
void quick_sort_impl(int *first, int *last, int depth, IntCompare compare);

template <>
void make_heap(int *first, int *last, IntCompare compare)
{
    int size = last - first;
    if (size >= 2) {
        int parent = ((size - 2) >> 1) + 1;
        do {
            --parent;
            int temp = first[parent];
            adjust_heap(first, parent, size, parent, temp, compare);
        } while (parent != 0);
    }
}

// quick_sort_loop's body again: called through that, two registers differ.
template <>
void quick_sort_impl(int *first, int *last, int depth, IntCompare compare)
{
    while (last - first > kQuickSortLimit && depth > 0) {
        int *position = get_partition(first, last,
            median(*first, *(first + (last - first) / 2), *(last - 1), compare), compare);
        quick_sort_impl(position, last, --depth, compare);
        last = position;
    }
    if (depth == 0)
        partial_sort(first, last, last, compare);
}

template <>
void sort(int *first, int *last, IntCompare compare)
{
    if (first != last) {
        quick_sort_loop(first, last, 2 * Log2(last - first), compare);
        if (last - first > kQuickSortLimit) {
            insertion_sort(first, first + kQuickSortLimit, compare);
            insertion_sort_simple(first + kQuickSortLimit, last, compare);
        } else {
            insertion_sort(first, last, compare);
        }
    }
}

} // namespace eastl
