#include "game/simulator/utility/StringBuffer.h"

// Wii: the text, or as much of it as fits; a count of -1 takes it all, a count past the
// text's end stops at the end.
inline void StringBuffer::AppendInline(const char *text, int count)
{
    if (text == 0)
        return;
    if (count < 0) {
        count = strlen(text);
    } else {
        int end = 0;
        while (end < count && text[end] != 0)
            end++;
        if (end < count)
            count = end;
    }
    int length = strlen((const char *)field_0x0);
    if (count + length >= mCapacity)
        count = mCapacity - length - 1;
    int i;
    for (i = 0; i < count; i++)
        ((char *)field_0x0)[length + i] = text[i];
    ((char *)field_0x0)[length + i] = 0;
}

StringBuffer::StringBuffer(char *buffer, u32 capacity)
{
    field_0x0 = (u32)buffer;
    mCapacity = capacity;
    erase();
}

int StringBuffer::length() const
{
    return strlen((const char *)field_0x0);
}

void StringBuffer::erase()
{
    EraseInline();
}

void StringBuffer::append(const char *text, int count)
{
    if (text == 0)
        return;
    if (count < 0) {
        count = strlen(text);
    } else {
        int end = 0;
        while (end < count && text[end] != 0)
            end++;
        if (end < count)
            count = end;
    }
    int length = strlen((const char *)field_0x0);
    if (count + length >= mCapacity)
        count = mCapacity - length - 1;
    int i;
    for (i = 0; i < count; i++)
        ((char *)field_0x0)[length + i] = text[i];
    ((char *)field_0x0)[length + i] = 0;
}

const char *StringBuffer::c_str() const
{
    return (const char *)field_0x0;
}

u32 StringBuffer::buffer()
{
    return field_0x0;
}

void StringBuffer::copy(const char *text)
{
    EraseInline();
    AppendInline(text, -1);
}

void StringBuffer::copy(const StringBuffer &other)
{
    EraseInline();
    append(other, -1);
}

void StringBuffer::append(const StringBuffer &other, int count)
{
    AppendInline((const char *)other.field_0x0, count);
}

int StringBuffer::compare(const StringBuffer &other) const
{
    return strcmp((const char *)field_0x0, (const char *)other.field_0x0);
}

int StringBuffer::compareNoCase(const StringBuffer &other) const
{
    const char *text = (const char *)other.field_0x0;
    return compareNoCase(text, strlen(text));
}

int StringBuffer::compareNoCase(const char *text, int count) const
{
    const char *mine = (const char *)field_0x0;
    int length = strlen(mine);
    int n = length > count ? count : length;
    for (int i = 0; i < n; i++) {
        char a = mine[i];
        char b = text[i];
        if (a >= 'A' && a <= 'Z')
            a += 0x20;
        if (b >= 'A' && b <= 'Z')
            b += 0x20;
        int difference = a - b;
        if (difference != 0)
            return difference;
    }
    return length - count;
}

char StringBuffer::charAt(int index) const
{
    if (index >= 0 && index < (int)strlen((const char *)field_0x0))
        return ((const char *)field_0x0)[index];
    return 0;
}

void StringBuffer::appendChar(char c)
{
    char text[2];
    text[0] = c;
    text[1] = 0;
    AppendInline(text, -1);
}

void StringBuffer::appendNum(int value)
{
    char text[32];
    Sprintf(text, "%d", value);
    AppendInline(text, -1);
}
