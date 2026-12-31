#ifndef COMMON_EASTLVECTOR_H
#define COMMON_EASTLVECTOR_H

#include "common/eastl.h"

// The out-of-line members of eastl::vector (EASTL 1.03). The game has one copy per element
// type, in the unit that first used it. A template's own instantiation is link-once and lands
// outside .text, so each copy is an explicit specialization that calls the body here.
extern "C" void *memmove(void *to, const void *from, unsigned int size);

namespace eastl {

// The two ways the game's vectors get memory. Some call allocator::allocate(size, flags), which
// is inlined down to the debug operator new[]; others call the three-argument allocate out of
// line (0x1249B0).
struct InlineAllocate {
    template <class T, class Allocator>
    static T *Allocate(vector<T, Allocator> &v, unsigned int n)
    {
        return n ? (T *)v.mAllocator.allocate(n * sizeof(T)) : 0;
    }
};

struct AlignedAllocate {
    template <class T, class Allocator>
    static T *Allocate(vector<T, Allocator> &v, unsigned int n)
    {
        return v.DoAllocate(n);
    }
};

// How the elements are copied: the scalars and pointers as raw memory, the rest one at a time.
struct TrivialCopy {
    template <class T>
    static T *Copy(const T *first, const T *last, T *result)
    {
        return (T *)memcpy(result, first, (const char *)last - (const char *)first) + (last - first);
    }
    // Wii: uninitialized_copy_ptr and uninitialized_copy_impl. EASTL passes generic iterators even
    // for a memcpy, and DoInsertValues shows them: the compiler can't move the size over a loop.
    template <class T>
    static T *Uninitialized(const T *first, const T *last, T *result)
    {
        return UninitializedImp(generic_iterator<const T *>(first), generic_iterator<const T *>(last),
                                generic_iterator<T *>(result)).base();
    }
    template <class InputIterator, class ForwardIterator>
    static ForwardIterator UninitializedImp(InputIterator first, InputIterator last, ForwardIterator result)
    {
        return ForwardIterator(Copy(first.base(), last.base(), result.base()));
    }
    template <class T>
    static T *Backward(const T *first, const T *last, T *result)
    {
        return (T *)memmove(result - (last - first), first, (const char *)last - (const char *)first);
    }
    template <class T>
    static void Fill(T *first, T *last, const T &value)
    {
        FillImp(first, last, value);
    }
    template <class T>
    static void FillImp(T *first, T *last, T value)
    {
        for (; first != last; ++first)
            *first = value;
    }
    // Wii: uninitialized_fill_n_ptr
    template <class T>
    static void FillN(T *first, unsigned int n, T value)
    {
        for (; n-- > 0; ++first)
            *first = value;
    }
};

struct ElementCopy {
    template <class T>
    static T *Copy(T *first, T *last, T *result)
    {
        return eastl::copy(first, last, result);
    }
    template <class T>
    static T *Uninitialized(T *first, T *last, T *result)
    {
        return uninitialized_copy_ptr(first, last, result);
    }
    // The order of the decrements is proven by vector<SpriteSlot>'s DoInsertValue (0x1D0708).
    template <class T>
    static T *Backward(T *first, T *last, T *result)
    {
        while (last != first) {
            --result;
            --last;
            *result = *last;
        }
        return result;
    }
    template <class T>
    static void Fill(T *first, T *last, const T &value)
    {
        FillImp(first, last, value);
    }
    template <class T>
    static void FillImp(T *first, T *last, const T &value)
    {
        for (; first != last; ++first)
            *first = value;
    }
    // Wii: uninitialized_fill_n_ptr and uninitialized_fill_n_impl.
    template <class T>
    static void FillN(T *first, unsigned int n, const T &value)
    {
        FillNImpl(generic_iterator<T *>(first), n, value);
    }
    template <class Iterator, class T>
    static void FillNImpl(Iterator first, unsigned int n, const T &value)
    {
        Iterator current(first);
        for (; n > 0; --n, ++current)
            ::new (current.base()) T(value);
    }
};

// Wii: GetNewCapacity.
inline unsigned int vector_new_capacity(unsigned int capacity)
{
    return capacity > 0 ? 2 * capacity : 1;
}

template <class T, class Allocator>
inline void vector_destroy_and_free(vector<T, Allocator> &v)
{
    v.DoDestroyValues(v.mpBegin, v.mpEnd);
    // EASTL's DoFree(mpBegin, mpCapacity - mpBegin): the size is unused, but it is computed
    // before the test, which keeps a 12-byte divide's constant alive across the free.
    const unsigned int capacity = v.mpCapacity - v.mpBegin;
    if (v.mpBegin)
        v.mAllocator.deallocate(v.mpBegin, capacity * sizeof(T));
}

// DoInsertValue(position, value).
template <class Alloc, class Copier, class T, class Allocator>
inline void vector_insert(vector<T, Allocator> &v, T *position, const T &value, Alloc, Copier)
{
    if (v.mpEnd != v.mpCapacity) {
        // The value may be an element that the move below shifts up by one.
        const T *source = &value;
        if (source >= position && source < v.mpEnd)
            ++source;
        ::new (v.mpEnd) T(*(v.mpEnd - 1));
        Copier::Backward(position, v.mpEnd - 1, v.mpEnd);
        *position = *source;
        ++v.mpEnd;
    } else {
        const unsigned int oldSize = v.mpEnd - v.mpBegin;
        const unsigned int newSize = vector_new_capacity(oldSize);
        T *const newData = Alloc::Allocate(v, newSize);
        T *newEnd = Copier::Uninitialized(v.mpBegin, position, newData);
        ::new (newEnd) T(value);
        newEnd = Copier::Uninitialized(position, v.mpEnd, ++newEnd);
        vector_destroy_and_free(v);
        v.mpBegin = newData;
        v.mpEnd = newEnd;
        v.mpCapacity = newData + newSize;
    }
}

// Wii: DoRealloc.
template <class Alloc, class Copier, class T, class Allocator>
inline T *vector_realloc(vector<T, Allocator> &v, unsigned int n, T *first, T *last, Alloc, Copier)
{
    T *const newData = Alloc::Allocate(v, n);
    Copier::Uninitialized(first, last, newData);
    return newData;
}

// reserve(n).
template <class Alloc, class Copier, class T, class Allocator>
inline void vector_reserve(vector<T, Allocator> &v, unsigned int n, Alloc alloc, Copier copier)
{
    if (n > (unsigned int)(v.mpCapacity - v.mpBegin)) {
        T *const newData = vector_realloc(v, n, v.mpBegin, v.mpEnd, alloc, copier);
        vector_destroy_and_free(v);
        const int oldSize = v.mpEnd - v.mpBegin;
        v.mpBegin = newData;
        v.mpEnd = newData + oldSize;
        v.mpCapacity = newData + n;
    }
}

// DoInsertValues(position, n, value).
template <class Alloc, class Copier, class T, class Allocator>
inline void vector_insert_n(vector<T, Allocator> &v, T *position, unsigned int n, const T &value,
                            Alloc, Copier)
{
    if (n <= (unsigned int)(v.mpCapacity - v.mpEnd)) {
        if (n > 0) {
            // A copy, because the value may be an element that the move below shifts.
            const T temp = value;
            const unsigned int extra = v.mpEnd - position;
            T *const oldEnd = v.mpEnd;
            if (n < extra) {
                Copier::Uninitialized(oldEnd - n, oldEnd, oldEnd);
                v.mpEnd += n;
                Copier::Backward(position, oldEnd - n, oldEnd);
                Copier::Fill(position, position + n, temp);
            } else {
                Copier::FillN(oldEnd, n - extra, temp);
                v.mpEnd += n - extra;
                Copier::Uninitialized(position, oldEnd, v.mpEnd);
                v.mpEnd += extra;
                Copier::Fill(position, oldEnd, temp);
            }
        }
    } else {
        const unsigned int oldSize = v.mpEnd - v.mpBegin;
        const unsigned int growSize = vector_new_capacity(oldSize);
        const unsigned int newSize = growSize > oldSize + n ? growSize : oldSize + n;
        T *const newData = Alloc::Allocate(v, newSize);
        T *newEnd = Copier::Uninitialized(v.mpBegin, position, newData);
        Copier::FillN(newEnd, n, value);
        newEnd += n;
        newEnd = Copier::Uninitialized(position, v.mpEnd, newEnd);
        vector_destroy_and_free(v);
        v.mpBegin = newData;
        v.mpEnd = newEnd;
        v.mpCapacity = newData + newSize;
    }
}

// operator=(other).
template <class Alloc, class Copier, class T, class Allocator>
inline vector<T, Allocator> &vector_assign(vector<T, Allocator> &v, const vector<T, Allocator> &other,
                                           Alloc alloc, Copier copier)
{
    if (&other != &v) {
        const unsigned int n = other.size();
        if (n > (unsigned int)(v.mpCapacity - v.mpBegin)) {
            T *const newData = vector_realloc(v, n, other.mpBegin, other.mpEnd, alloc, copier);
            vector_destroy_and_free(v);
            v.mpBegin = newData;
            v.mpCapacity = newData + n;
        } else if (n > (unsigned int)(v.mpEnd - v.mpBegin)) {
            Copier::Copy(other.mpBegin, other.mpBegin + (v.mpEnd - v.mpBegin), v.mpBegin);
            Copier::Uninitialized(other.mpBegin + (v.mpEnd - v.mpBegin), other.mpEnd, v.mpEnd);
        } else {
            T *const position = Copier::Copy(other.mpBegin, other.mpEnd, v.mpBegin);
            v.DoDestroyValues(position, v.mpEnd);
        }
        v.mpEnd = v.mpBegin + n;
    }
    return v;
}

}  // namespace eastl

#define VECTOR_INSERT(T, ALLOCATE, COPY)                                                       \
    template <>                                                                                \
    void eastl::vector<T, eastl::allocator>::DoInsertValue(T *position, T const &value)        \
    {                                                                                          \
        vector_insert(*this, position, value, ALLOCATE(), COPY());                             \
    }

#define VECTOR_RESERVE(T, ALLOCATE, COPY)                                                      \
    template <>                                                                                \
    void eastl::vector<T, eastl::allocator>::reserve(unsigned int n)                           \
    {                                                                                          \
        vector_reserve(*this, n, ALLOCATE(), COPY());                                          \
    }

#define VECTOR_INSERT_N(T, ALLOCATE, COPY)                                                     \
    template <>                                                                                \
    void eastl::vector<T, eastl::allocator>::DoInsertValues(T *position, unsigned int n,       \
                                                            T const &value)                    \
    {                                                                                          \
        vector_insert_n(*this, position, n, value, ALLOCATE(), COPY());                        \
    }

#define VECTOR_ASSIGN(T, ALLOCATE, COPY)                                                       \
    template <>                                                                                \
    eastl::vector<T, eastl::allocator> &eastl::vector<T, eastl::allocator>::operator=(         \
        const eastl::vector<T, eastl::allocator> &other)                                       \
    {                                                                                          \
        return vector_assign(*this, other, ALLOCATE(), COPY());                                \
    }

#endif
