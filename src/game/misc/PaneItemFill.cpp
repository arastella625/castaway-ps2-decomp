#include "common/eastl.h"

class PaneItem;

namespace eastl {
// Wii: fill_n_imp<true>::do_fill, inlined into the function below.
template <class T, class Count>
inline T *do_fill(T *first, Count n, const T &value)
{
    const T item = value;
    for (; n-- > 0; ++first)
        *first = item;
    return first;
}

template <>
PaneItem **uninitialized_fill_n_ptr(PaneItem **first, unsigned int n, PaneItem *const &value)
{
    return do_fill(first, n, value);
}
}
