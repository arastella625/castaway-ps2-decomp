#ifndef COMMON_EASTL_SORT_H
#define COMMON_EASTL_SORT_H

#include "common/eastl.h"

// What eastl::sort is made of. The names are Wii's, where most of these are functions; PS2
// inlines all but quick_sort_impl and make_heap into sort. Those three are in EASTLSort.cpp.
namespace eastl {

// Below this many elements the insertion sort does the work.
enum { kQuickSortLimit = 28 };

template <class T, class Compare>
inline const T &median(const T &a, const T &b, const T &c, Compare compare)
{
    if (compare(a, b)) {
        if (compare(b, c))
            return b;
        else if (compare(a, c))
            return c;
        else
            return a;
    } else if (compare(a, c)) {
        return a;
    } else if (compare(b, c)) {
        return c;
    }
    return b;
}

template <class T, class Compare>
inline T *get_partition(T *first, T *last, T pivot, Compare compare)
{
    for (;; ++first) {
        while (compare(*first, pivot))
            ++first;
        --last;
        while (compare(pivot, *last))
            --last;
        if (first >= last)
            return first;
        swap(*first, *last);
    }
}

template <class T, class Compare>
inline void promote_heap(T *first, int top, int position, T value, Compare compare)
{
    for (int parent = (position - 1) >> 1; position > top && compare(first[parent], value);
         parent = (position - 1) >> 1) {
        first[position] = first[parent];
        position = parent;
    }
    first[position] = value;
}

template <class T, class Compare>
inline void adjust_heap(T *first, int top, int size, int position, T value, Compare compare)
{
    int child = 2 * position + 2;
    for (; child < size; child = 2 * child + 2) {
        if (compare(first[child], first[child - 1]))
            --child;
        first[position] = first[child];
        position = child;
    }
    if (child == size) {
        first[position] = first[child - 1];
        position = child - 1;
    }
    promote_heap(first, top, position, value, compare);
}

template <class T, class Compare>
void make_heap(T *first, T *last, Compare compare);

template <class T, class Compare>
inline void pop_heap(T *first, T *last, Compare compare)
{
    T bottom = *(last - 1);
    *(last - 1) = *first;
    adjust_heap(first, 0, last - first - 1, 0, bottom, compare);
}

template <class T, class Compare>
inline void sort_heap(T *first, T *last, Compare compare)
{
    for (; last - first > 1; --last)
        pop_heap(first, last, compare);
}

template <class T, class Compare>
inline void partial_sort(T *first, T *middle, T *last, Compare compare)
{
    make_heap(first, middle, compare);
    for (T *i = middle; i < last; ++i) {
        if (compare(*i, *first)) {
            T temp = *i;
            *i = *first;
            adjust_heap(first, 0, middle - first, 0, temp, compare);
        }
    }
    sort_heap(first, middle, compare);
}

template <class T, class Compare>
inline void insertion_sort(T *first, T *last, Compare compare)
{
    if (first != last) {
        T *current;
        T *next;
        T *sorted = first;
        for (++sorted; sorted != last; ++sorted) {
            T temp(*sorted);
            for (next = current = sorted, --current; next != first && compare(temp, *current);
                 --next, --current)
                *next = *current;
            *next = temp;
        }
    }
}

// Something before first must not be larger than any of the elements.
template <class T, class Compare>
inline void insertion_sort_simple(T *first, T *last, Compare compare)
{
    for (T *current = first; current != last; ++current) {
        T *end = current;
        T *prev = current;
        T value = *current;
        for (--prev; compare(value, *prev); --end, --prev)
            *end = *prev;
        *end = value;
    }
}

template <class T, class Compare>
void quick_sort_impl(T *first, T *last, int depth, Compare compare);

// quick_sort_impl's body, which sort has inlined once.
template <class T, class Compare>
inline void quick_sort_loop(T *first, T *last, int depth, Compare compare)
{
    while (last - first > kQuickSortLimit && depth > 0) {
        T *position = get_partition(first, last,
            median(*first, *(first + (last - first) / 2), *(last - 1), compare), compare);
        quick_sort_impl(position, last, --depth, compare);
        last = position;
    }
    if (depth == 0)
        partial_sort(first, last, last, compare);
}

inline int Log2(int n)
{
    int i;
    for (i = 0; n; ++i)
        n >>= 1;
    return i - 1;
}

} // namespace eastl

#endif
