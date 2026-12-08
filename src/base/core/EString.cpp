#include "common/EString.h"
#include "common/StringFunctions.h"
#include "base/core/EStream.h"
#include "common/eastl.h"
#include "game/simulator/core2/TreeStack.h"

void EString::SetToNull()
{
    data = m_null;
}

int EString::GetLength() const
{
    return strlen(data);
}

// Wii: ASCII only, in place.
EString &EString::MakeUpper()
{
    for (char *p = data; *p; p++) {
        if (*p >= 'a' && *p <= 'z') {
            *p -= 0x20;
        }
    }
    return *this;
}

EString &EString::MakeLower()
{
    strlwr(data);
    return *this;
}

EStream &operator<<(EStream &stream, const EString &text)
{
    stream.WriteString(text.data);
    return stream;
}

void EString::FreeBuffer(char *characters)
{
    MainHeap()->Free(characters);
}

void EString::Deallocate(char *characters)
{
    if (characters != m_null) {
        FreeBuffer(characters);
    }
}

// Wii: a null or empty text gives the shared empty string; so does a failed allocation.
void EString::MakeCopy(const char *text)
{
    unsigned int length;
    if (text) {
        length = strlen(text);
    } else {
        length = 0;
    }
    if (length) {
        unsigned int size = length + 1;
        char *copy = (char *)MainHeap()->MallocWrapper(size, 0);
        if (copy) {
            memcpy(copy, text, size);
            data = copy;
            return;
        }
    }
    data = m_null;
}

void EString::Empty()
{
    if (data != m_null) {
        FreeBuffer(data);
    }
    data = m_null;
}
// Wii: MakeCopy's body, then the old buffer freed as Deallocate does; PS2 inlines both.
EString &EString::operator=(const char *text)
{
    char *old = data;
    unsigned int length;
    if (text) {
        length = strlen(text);
    } else {
        length = 0;
    }
    if (length) {
        unsigned int size = length + 1;
        char *copy = (char *)MainHeap()->MallocWrapper(size, 0);
        if (copy) {
            memcpy(copy, text, size);
            data = copy;
            goto copied;
        }
    }
    data = m_null;
copied:
    if (old != m_null) {
        FreeBuffer(old);
    }
    return *this;
}

// The first count characters (all of them when count is longer, none when negative).
EString EString::Left(int count) const
{
    count = count < 0 ? 0 : (count > (int)strlen(data) ? strlen(data) : count);
    EString result(*this);
    result.data[count] = 0;
    return result;
}

char *EString::AllocBuffer(int size)
{
    return (char *)MainHeap()->MallocWrapper(size, 0);
}

// Wii: both strings copied into one buffer; empty when both are empty or the allocation
// fails.
EString::EString(const char *first, const char *second)
{
    unsigned int firstLength = first ? strlen(first) : 0;
    unsigned int secondLength = second ? strlen(second) : 0;
    unsigned int length = firstLength + secondLength;
    if (length) {
        char *copy = AllocBuffer(length + 1);
        if (copy) {
            memcpy(copy, first, firstLength);
            memcpy(copy + firstLength, second, secondLength + 1);
            data = copy;
            return;
        }
    }
    SetToNull();
}
