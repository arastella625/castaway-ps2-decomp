#include "base/core/ewcs.h"
#include "common/StringFunctions.h"

// ewcslen's body, which ewcscat has inlined in the game (an out-of-line function in the same
// file is not inlined by this compiler).
static inline int WideLength(const u16 *text)
{
    int length = 0;
    while (*text) {
        text++;
        length++;
    }
    return length;
}

unsigned int ewcslen(const u16 *text)
{
    int length = 0;
    while (*text) {
        text++;
        length++;
    }
    return length;
}

int ewcscmp(const u16 *a, const u16 *b)
{
    int difference;
    while ((difference = *a - *b) == 0 && *a++ && *b++) {
    }
    return difference;
}

u16 *ewcscpy(u16 *to, const u16 *from)
{
    u16 *start = to;
    while (*from) {
        *to++ = *from++;
    }
    *to = 0;
    return start;
}

int ewcsncmp(const u16 *a, const u16 *b, int count)
{
    int difference;
    int i = 0;
    while ((difference = *a - *b, i++, difference == 0) && *a++ && *b++ && i < count) {
    }
    return difference;
}

const u16 *ewcschr(const u16 *text, u16 c)
{
    while (*text && *text != c) {
        text++;
    }
    return *text ? text : 0;
}

static inline const u16 *WideChr(const u16 *text, u16 c)
{
    while (*text && *text != c) {
        text++;
    }
    return *text ? text : 0;
}

static inline int WideNCmp(const u16 *a, const u16 *b, int count)
{
    int difference;
    int i = 0;
    while ((difference = *a - *b, i++, difference == 0) && *a++ && *b++ && i < count) {
    }
    return difference;
}

// Wii: finds the first character with ewcschr, then compares with ewcsncmp; both inlined.
const u16 *ewcsstr(const u16 *text, const u16 *find)
{
    int length = WideLength(find);
    u16 first = *find;
    if (length == 0) {
        return 0;
    }
    while ((text = WideChr(text, first)) != 0) {
        if (WideNCmp(text, find, length) == 0) {
            break;
        }
        text++;
    }
    return text;
}

u16 *ewcscat(u16 *to, const u16 *from)
{
    u16 *start = to;
    to += WideLength(start);
    while (*from) {
        *to++ = *from++;
    }
    *to = 0;
    return start;
}

unsigned int CopyCharStrToWString(const char *from, u16 *to, unsigned int size)
{
    unsigned int count = 0;
    while (*from && count < size - 1) {
        *to++ = *from++;
        count++;
    }
    *to = 0;
    return count;
}

unsigned int IntToWString(int value, u16 *to, unsigned int size, int width)
{
    char buffer[32];
    if (!width) {
        Sprintf(buffer, "%d", value);
    } else {
        Sprintf(buffer, "%0*d", width, value);
    }
    return CopyCharStrToWString(buffer, to, size);
}

// As strncpy: the rest of the buffer is cleared, and a full one gets no terminator. The Wii's
// `unsigned long` is 32 bits; the decrements here are too, so the PS2 count is a u32.
// common/EGlobal.h still declares it with the Wii's type, so symbols.txt has both names.
u16 *ewcsncpy(u16 *to, const u16 *from, u32 count)
{
    u16 *start = to;
    while (*from && count) {
        *to++ = *from++;
        count--;
    }
    while (count) {
        *to++ = 0;
        count--;
    }
    return start;
}

// Wii: StrLenC16 (the PS2 name list has the name at 0x3DEF50). 0 for no string.
int StrLenC16(const u16 *text)
{
    if (!text)
        return 0;
    int length = 0;
    while (*text) {
        text++;
        length++;
    }
    return length;
}
