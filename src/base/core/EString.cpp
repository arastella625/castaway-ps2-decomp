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