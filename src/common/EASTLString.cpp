#include "common/eastl.h"

extern "C" void *memmove(void *to, const void *from, unsigned int size);

// eastl::string's out-of-line members, as in EASTL 1.03.
typedef eastl::basic_string<char, eastl::allocator> String;

static inline char *CopyChars(const char *first, const char *last, char *to)
{
    memcpy(to, first, last - first);
    return to + (last - first);
}

// 16 of 93 words differ, all scheduling: the game compares the capacity with 8 before it loads
// the 8, and works in one register. Tried: the capacity helper as a conditional expression both
// ways round, as two returns and as a variable; the length in one step and in two.
#ifdef NON_MATCHING
// Wii: GetNewCapacity: eight characters at first, then double.
static inline unsigned int GetNewCapacity(unsigned int capacity)
{
    return capacity > 8 ? 2 * capacity : 8;
}

template <>
String &String::append(const char *first, const char *last)
{
    if (first != last) {
        const unsigned int oldSize = mpEnd - mpBegin;
        const unsigned int n = last - first;
        const unsigned int capacity = (mpCapacity - mpBegin) - 1;
        const unsigned int newSize = oldSize + n;
        if (newSize > capacity) {
            const unsigned int length = eastl::max(GetNewCapacity(capacity), newSize) + 1;
            char *const newBegin = (char *)mAllocator.allocate(length);
            char *newEnd = CopyChars(mpBegin, mpEnd, newBegin);
            newEnd = CopyChars(first, last, newEnd);
            *newEnd = 0;
            if ((mpCapacity - mpBegin) > 1 && mpBegin)
                mAllocator.deallocate(mpBegin);
            mpBegin = newBegin;
            mpEnd = newEnd;
            mpCapacity = newBegin + length;
        } else {
            // The first character goes last, over the old end, so the string stays whole.
            const char *second = first;
            ++second;
            CopyChars(second, last, mpEnd + 1);
            mpEnd[n] = 0;
            *mpEnd = *first;
            mpEnd += n;
        }
    }
    return *this;
}

#endif

static inline void Erase(String &s, char *first, char *last)
{
    if (first != last) {
        memmove(first, last, (s.mpEnd - last) + 1);
        s.mpEnd -= last - first;
    }
}

template <>
String &String::assign(const char *first, const char *last)
{
    const unsigned int n = last - first;
    if (n <= (unsigned int)(mpEnd - mpBegin)) {
        memcpy(mpBegin, first, n);
        Erase(*this, mpBegin + n, mpEnd);
    } else {
        memcpy(mpBegin, first, mpEnd - mpBegin);
        append(first + (mpEnd - mpBegin), last);
    }
    return *this;
}
