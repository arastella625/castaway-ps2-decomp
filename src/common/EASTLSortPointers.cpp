#include "common/eastl_sort.h"

#include "game/simulator/core2/FamilyImpl.h"

class ObjSelector;

// eastl::sort for lists of pointers: the families, which Neighborhood::Load sorts by the order
// they were made in, and object selectors. The int one is for Neighborhood::LoadHouse's lots, whose
// compare takes references. EASTLSort.cpp has the one for the motives' numbers.
typedef bool (*FamilyCompare)(Family *const &, Family *const &);
typedef bool (*SelectorCompare)(ObjSelector *, ObjSelector *);
typedef bool (*HouseCompare)(const int &, const int &);

#define SORT(T, Compare) \
    template <>                                                                                    \
    void quick_sort_impl(T *first, T *last, int depth, Compare compare);                           \
    template <>                                                                                    \
    void make_heap(T *first, T *last, Compare compare)                                             \
    {                                                                                              \
        int size = last - first;                                                                   \
        if (size >= 2) {                                                                           \
            int parent = ((size - 2) >> 1) + 1;                                                    \
            do {                                                                                   \
                --parent;                                                                          \
                T temp = first[parent];                                                            \
                adjust_heap(first, parent, size, parent, temp, compare);                           \
            } while (parent != 0);                                                                 \
        }                                                                                          \
    }                                                                                              \
    template <>                                                                                    \
    void quick_sort_impl(T *first, T *last, int depth, Compare compare)                            \
    {                                                                                              \
        while (last - first > kQuickSortLimit && depth > 0) {                                      \
            T *position = get_partition(first, last,                                               \
                median(*first, *(first + (last - first) / 2), *(last - 1), compare), compare);     \
            quick_sort_impl(position, last, --depth, compare);                                     \
            last = position;                                                                       \
        }                                                                                          \
        if (depth == 0)                                                                            \
            partial_sort(first, last, last, compare);                                              \
    }                                                                                              \
    template <>                                                                                    \
    void sort(T *first, T *last, Compare compare)                                                  \
    {                                                                                              \
        if (first != last) {                                                                       \
            quick_sort_loop(first, last, 2 * Log2(last - first), compare);                         \
            if (last - first > kQuickSortLimit) {                                                  \
                insertion_sort(first, first + kQuickSortLimit, compare);                           \
                insertion_sort_simple(first + kQuickSortLimit, last, compare);                     \
            } else {                                                                               \
                insertion_sort(first, last, compare);                                              \
            }                                                                                      \
        }                                                                                          \
    }

namespace eastl {
SORT(FamilyImpl *, FamilyCompare)
SORT(ObjSelector *, SelectorCompare)
SORT(int, HouseCompare)
}
