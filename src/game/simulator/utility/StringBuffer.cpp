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
