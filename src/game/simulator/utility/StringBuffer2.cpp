#include "game/simulator/utility/StringBuffer2.h"
#include "base/core/ewcs.h"
#include "common/StringFunctions.h"

// The 16-bit twin of StringBuffer.cpp, with the same shapes: the text, or as much of it as
// fits; a count of -1 takes it all, a count past the text's end stops at the end.
inline void StringBuffer2::AppendInline(const u16 *text, int count)
{
    if (text == 0)
        return;
    if (count < 0) {
        count = ewcslen(text);
    } else {
        int end = 0;
        while (end < count && text[end] != 0)
            end++;
        if (end < count)
            count = end;
    }
    int length = ewcslen(field_0x0);
    if (count + length >= mCapacity)
        count = mCapacity - length - 1;
    int i;
    for (i = 0; i < count; i++)
        field_0x0[length + i] = text[i];
    field_0x0[length + i] = 0;
}

StringBuffer2::StringBuffer2(u16 *buffer, u32 capacity)
{
    field_0x0 = buffer;
    mCapacity = capacity;
    erase();
}

int StringBuffer2::length() const
{
    return ewcslen(field_0x0);
}

void StringBuffer2::erase()
{
    EraseInline();
}

void StringBuffer2::append(const u16 *text, int count)
{
    if (text == 0)
        return;
    if (count < 0) {
        count = ewcslen(text);
    } else {
        int end = 0;
        while (end < count && text[end] != 0)
            end++;
        if (end < count)
            count = end;
    }
    int length = ewcslen(field_0x0);
    if (count + length >= mCapacity)
        count = mCapacity - length - 1;
    int i;
    for (i = 0; i < count; i++)
        field_0x0[length + i] = text[i];
    field_0x0[length + i] = 0;
}

const u16 *StringBuffer2::c_str() const
{
    return field_0x0;
}

void StringBuffer2::copy(const u16 *text)
{
    EraseInline();
    AppendInline(text, -1);
}

void StringBuffer2::copy(const StringBuffer2 &other)
{
    EraseInline();
    append(other, -1);
}

void StringBuffer2::append(const StringBuffer2 &other, int count)
{
    AppendInline(other.field_0x0, count);
}

// Wii also has charAt, which PS2 dropped.
u16 *StringBuffer2::AddrAt(int index)
{
    if (index >= 0 && index < (int)ewcslen(field_0x0))
        return &field_0x0[index];
    return 0;
}

void StringBuffer2::appendNum(int value)
{
    char text[0x20];
    u16 wide[0x20];
    Sprintf(text, "%d", value);
    CopyCharStrToWString(text, wide, 0x20);
    AppendInline(wide, -1);
}

#ifdef NON_MATCHING
// 39 of 68 words align (dd.py). The logic is the Wii's; the difference is the inner loop's
// layout: the game copies its exit test in front of the loop (blez) and sets the found flag in
// the outer loop's delay slot, where ours jumps into the loop body. Tried: an int flag, the flag
// declared outside, while loops inside and out, the pointer stepped in the for, text[i] instead
// of a pointer, the character in a local, continue on a match, and the start parameter as the
// index.
int StringBuffer2::find(const u16 *text, int start) const
{
    int textLength = ewcslen(text);
    int last = (int)ewcslen(field_0x0) - textLength + 1;
    for (int pos = start; pos < last; pos++) {
        const u16 *p = text;
        bool found = true;
        for (int i = 0; i < textLength; i++) {
            if (CharAtInline(pos + i) != *p) {
                found = false;
                break;
            }
            p++;
        }
        if (found)
            return pos;
    }
    return -1;
}
#endif

// Wii's name. Plain characters, widened on the heap first.
void StringBuffer2::assignDebug(const char *text)
{
    int size = strlen(text) + 1;
    u16 *wide = new u16[size];
    CopyCharStrToWString(text, wide, size);
    EraseInline();
    if (wide)
        AppendInline(wide, -1);
    delete[] wide;
}
