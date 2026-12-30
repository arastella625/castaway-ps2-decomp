#include "common/EASTLVector.h"
#include "common/types.h"

class ISimInstance;
class TreeInstance;

// The library's debug operator new[] with an alignment and an offset (0x3C07C8).
void *operator new[](unsigned int size, unsigned int alignment, unsigned int offset, const char *name,
                     int flags, unsigned int debugFlags, const char *file, int line);

namespace eastl {

void *allocator::allocate(unsigned int size, unsigned int alignment, unsigned int offset)
{
    if (alignment <= 8)
        return ::new ("EASTL", 0, 0, "../../common/EASTL/1.03.00/include/EASTL/allocator.h", 0xd1) char[size];
    return ::new (alignment, offset, "EASTL", 0, 0, "../../common/EASTL/1.03.00/include/EASTL/allocator.h", 0xe5) char[size];
}

template <>
void *fixed_node_pool<12, 400, 4, 0, 0>::allocate(unsigned int size, unsigned int alignment, unsigned int)
{
    if (alignment <= 8)
        return allocate(size);
    return allocate(size);
}

} // namespace eastl

// EASTL's: the iterator steps on before its old node goes.
#define LIST_REMOVE(T)                                                                         \
    template <>                                                                                \
    void eastl::list<T, eastl::allocator>::remove(T const &value)                              \
    {                                                                                          \
        iterator current(mNode.mpNext);                                                        \
        while (current.mpNode != (ListNode<T> *)&mNode) {                                      \
            if (current.mpNode->mValue != value) {                                             \
                ++current;                                                                     \
            } else {                                                                           \
                ++current;                                                                     \
                DoErase((ListNodeBase *)current.mpNode->mpPrev);                               \
            }                                                                                  \
        }                                                                                      \
    }

LIST_REMOVE(ISimInstance *)
LIST_REMOVE(TreeInstance *)

template <>
bool eastl::vector<s16, eastl::allocator>::empty() const
{
    return mpBegin == mpEnd;
}

template <>
bool eastl::stack<int, eastl::vector<int, eastl::allocator> >::empty() const
{
    return c.mpBegin == c.mpEnd;
}
