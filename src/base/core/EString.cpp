#include "common/VarArgs.h"
#include "common/EString.h"
#include "common/StringFunctions.h"
#include "base/core/EStream.h"
#include "base/core/EFile.h"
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

// Wii: works on a copy in a 260-byte buffer (MAX_PATH: both builds' frames have room for
// exactly that). The Wii builds the result by hand; the PS2 calls MakeCopy. The text is
// copied again from the original, past the separator's offset in the copy.
EString EString::ExtractFilename() const
{
    char buffer[260];
    char *path = buffer;
    const char *text = data;
    if (path != text)
        strcpy(path, text);
    char *found = strchr(path, '\\');
    while (found) {
        *found = '/';
        found = strchr(found, '\\');
    }
    const char *name;
    if ((found = strrchr(path, '/')) == 0 && (found = strrchr(path, ':')) == 0)
        name = path;
    else
        name = strcpy(path, text + (found - path) + 1);
    return EString(name);
}

// operator='s body with a text that can't be null, which both callers below inline.
static inline void AssignText(EString &string, const char *text)
{
    char *old = string.data;
    unsigned int length = strlen(text);
    if (length) {
        unsigned int size = length + 1;
        char *copy = (char *)MainHeap()->MallocWrapper(size, 0);
        if (copy) {
            memcpy(copy, text, size);
            string.data = copy;
            goto copied;
        }
    }
    string.data = EString::m_null;
copied:
    if (old != EString::m_null) {
        string.FreeBuffer(old);
    }
}

EString &EString::Convert(int number)
{
    char buffer[0x28];
    Snprintf(buffer, sizeof(buffer), "%d", number);
    buffer[sizeof(buffer) - 1] = 0;
    AssignText(*this, buffer);
    return *this;
}

// Wii: reads at most 1 KB of text.
EStream &operator>>(EStream &stream, EString &text)
{
    char buffer[0x400];
    stream.ReadString(buffer, sizeof(buffer));
    AssignText(text, buffer);
    return stream;
}

// Wii: reads up to a terminating zero one byte at a time, appending each 63 bytes as they
// fill the buffer.
EFile &operator>>(EFile &file, EString &text)
{
    char buffer[0x40];
    int count = 0;
    text.Empty();
    for (;;) {
        char *next = buffer + count;
        file.Read(next, 1);
        if (!*next)
            break;
        count++;
        if (count == 0x3f) {
            buffer[0x3f] = 0;
            text += buffer;
            count = 0;
        }
    }
    text += buffer;
    return file;
}

// Wii: joins through the two-string constructor and assigns the result's characters.
EString &EString::operator+=(const char *text)
{
    *this = *this + text;
    return *this;
}

// The result is strcmp's when both have characters.
int EString::Compare(const char *text) const
{
    if (!*data) {
        if (!text || !*text)
            return 0;
        return -1;
    }
    if (!text || !*text)
        return 1;
    return strcmp(data, text);
}

int EString::CompareNoCase(const char *text) const
{
    if (!*data) {
        if (!text || !*text)
            return 0;
        return -1;
    }
    if (!text || !*text)
        return 1;
    return stricmp(data, text);
}

EString EString::Mid(int start, int count) const
{
    if (count == -1)
        return EString(data + start);
    return EString(data + start).Left(count);
}

// The characters a Windows file name cannot have become underscores. Our name.
EString &EString::ReplaceReserved()
{
    char *to = data;
    for (char *from = data; *from; from++, to++) {
        u8 c;
        switch (*from) {
        case '"':
        case '#':
        case '*':
        case '/':
        case ':':
        case '<':
        case '>':
        case '?':
        case '\\':
        case '|':
            c = '_';
            break;
        default:
            c = *from;
            break;
        }
        *to = c;
    }
    return *this;
}

void EString::SlashesToBackslashes()
{
    for (char *c = data; *c; c++) {
        if (*c == '/')
            *c = '\\';
    }
}

EString &EString::MakeLegalSymbolName()
{
    for (char *text = data; *text; text++) {
        if (*text >= 'a' && *text <= 'z')
            *text = *text - 0x20;
        else if (!(*text >= 'A' && *text <= 'Z') && !(*text >= '0' && *text <= '9'))
            *text = '_';
    }
    return *this;
}

#ifdef NON_MATCHING
// 75 of 97 words by the verifier, but almost all of it is one saved register: the game keeps the
// address of the first unnamed argument in $s0 across Vsnprintf and only then copies it to $s6
// for the second VA_START; this build copies it before the call, so it needs six saved
// registers, not seven, and every later one is renamed. Tried: the list through a pointer, set
// before or after the first VA_START, for one or both calls; the new size as a local.
// Measures the text first, then makes room for it. An empty result leaves the shared empty
// string, but the text is still written.
const char *EString::Format(const char *format, ...)
{
    VaList args;
    VaList *list = &args;
    VA_START(*list, format);
    int length = Vsnprintf(0, 0, format, list);
    if (length) {
        int oldLength = strlen(data);
        if (oldLength < length) {
            int size = length + 1;
            char *buffer = (char *)MainHeap()->MallocWrapper(size, 0);
            if (buffer) {
                memcpy(buffer, data, oldLength + 1);
                if (data != m_null)
                    FreeBuffer(data);
                data = buffer;
            }
        }
    } else {
        Empty();
    }
    VA_START(*list, format);
    Vsprintf(data, format, list);
    return data;
}
#endif

void EString::operator delete(void *string)
{
    MainHeap()->Free(string);
}
