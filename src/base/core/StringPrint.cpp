#include "common/types.h"
#include "common/VarArgs.h"

extern "C" void *memcpy(void *to, const void *from, unsigned int size);

// Wii names. The last argument is the compiler's va_list, which the EE passes by address.
typedef bool (*Writer8)(const char *text, u32 length, void *context);
int VprintfCore8(Writer8 writer, void *context, const char *format, void *args); // 0x3D6190
f32 local_atof(const char *text, const char **end);                              // 0x3D6B40

// What StringWriter8 is given.
struct StringWriterContext {
    char *buffer; // 0x0  null to count only
    u32 position; // 0x4
    u32 size;     // 0x8
    int field_0xc;

    StringWriterContext(char *to, u32 count) : buffer(to), position(0), size(count), field_0xc(0) {}
};

// Wii: keeps each character's low byte. Returns how many were copied.
u32 CopyWStringToCharStr(const u16 *from, char *to, u32 size)
{
    u32 count = 0;
    while (*from && count < size - 1) {
        *to++ = (char)*from++;
        count++;
    }
    *to = 0;
    return count;
}

// Writes what fits and says yes either way.
bool StringWriter8(const char *text, u32 length, void *context)
{
    StringWriterContext *out = (StringWriterContext *)context;
    u32 count = out->size - out->position;
    if (out->size >= out->position + length)
        count = length;
    if (out->buffer)
        memcpy(out->buffer + out->position, text, count);
    out->position += count;
    return true;
}

static inline int Print(char *buffer, u32 size, const char *format, void *args)
{
    StringWriterContext context(buffer, size);
    int length = VprintfCore8(StringWriter8, &context, format, args);
    if (buffer && length >= 0) {
        if ((u32)length < size)
            buffer[length] = 0;
        else
            buffer[size - 1] = 0;
    }
    return length;
}

int Vsnprintf(char *buffer, u32 size, const char *format, void *args)
{
    return Print(buffer, size, format, args);
}

int Vsprintf(char *buffer, const char *format, void *args)
{
    return Print(buffer, 0x7FFFFFFF, format, args);
}

f32 AtoF(const char *text)
{
    return local_atof(text, 0);
}

// The text is dropped: only its length comes back.
int Printf(const char *format, ...)
{
    char buffer[512];
    VaList args;
    VaList *list = &args;
    VA_START(*list, format);
    return Print(buffer, sizeof(buffer), format, list);
}

int Sprintf(char *buffer, const char *format, ...)
{
    VaList args;
    VA_START(args, format);
    return Print(buffer, 0x7FFFFFFF, format, &args);
}

int Snprintf(char *buffer, u32 size, const char *format, ...)
{
    VaList args;
    VA_START(args, format);
    return Print(buffer, size, format, &args);
}

extern "C" unsigned int strlen(const char *text);
extern "C" float modff(float value, float *whole); // 0x47A980

// Wii: FormatData, one parsed printf conversion. Field and enumerator names ours, from what
// ReadFormat8 and WriteDouble do with them.
struct FormatData {
    enum { NO_PRECISION = 0x7FFFFFFF };

    int mAlignment;    // 0x00  0 left, 1 right (the default), 2 right with zeros
    int mSign;         // 0x04  1 only a minus, 2 '+' before a positive number, 3 a space
    int mAlternate;    // 0x08  the # flag
    int mWidth;        // 0x0c
    int mPrecision;    // 0x10  NO_PRECISION when not given
    int mModifier;     // 0x14  the size letters: 1 hh, 2 h, 3 l, 4 ll, 5 j, 6 z, 7 t, 8 L, 10 to 14 I8 to I128
    int mType;         // 0x18  the conversion's letter

    FormatData()
        : mAlignment(1), mSign(1), mAlternate(0), mWidth(0), mPrecision(NO_PRECISION),
          mModifier(0), mType(0)
    {
    }
};

// Wii: the digits of a number, its decimal point's place and its sign. The digits start one
// character into the buffer, so that rounding up can put a 1 in front.
//
// Parked: 260 words, the game's size, and 221 of them line up. The game keeps the buffer in $fp
// and the sign in $s7, we have them the other way round; it returns `start` from both early exits
// without joining them; and it enters the last loop at its test, where we get a copy of the test.
// Tried: `out` set from `first` and from `start`, before and after the digits are copied; `first`
// set in two steps; the last loop as while, for, for (;;) and goto.
#ifdef NON_MATCHING
char *local_fcvt(f32 value, int precision, int *point, int *negative, char *buffer)
{
    union {
        f32 value;
        long bits;
    } number;
    f32 whole;
    f32 digit;
    int isNegative = 0;
    int count = 0;
    char *start = buffer;
    char *end = start + 59;

    if (point)
        *point = 0;
    number.value = value;
    if ((number.bits & 0x7F800000) == 0x7F800000) {
        if (number.bits & 0x7FFFFF) {
            start[0] = 'N';
            start[1] = 'A';
            start[2] = 'N';
            start[3] = 0;
        } else {
            start[0] = 'I';
            start[1] = 'N';
            start[2] = 'F';
            start[3] = 0;
        }
        return start;
    }
    if (value < 0.0f) {
        value = -value;
        isNegative = 1;
    }
    f32 fraction = modff(value, &whole);
    char *first = start;
    first++;
    char *out = first;
    if (value >= 1.0f) {
        while (whole != 0.0f) {
            digit = modff(whole * 0.1f, &whole);
            *end-- = (int)((digit + 0.01f) * 10.0f) + '0';
            count++;
        }
    }
    *buffer = 0;
    start = first;
    if (count) {
        end++;
        while (count--)
            *out++ = *end++;
    } else {
        *out++ = '0';
    }
    if (precision > 0 && point)
        *point = out - first;
    while (precision && fraction != 0.0f) {
        fraction = modff(fraction * 10.0f, &digit);
        *out++ = (int)digit + '0';
        precision--;
    }
    if (fraction != 0.0f) {
        end = out - 1;
        modff(fraction * 10.0f, &digit);
        if (digit > 4.0f) {
            for (;;) {
                if (*end == '.')
                    end--;
                if (++*end <= '9')
                    break;
                *end = '0';
                if (end == first) {
                    start = end - 1;
                    *start = '1';
                    break;
                }
                end--;
            }
        } else if (isNegative) {
            // What is left of a tiny negative number is 0, without the sign.
            for (;;) {
                if (end <= first)
                    break;
                if (*end == '.')
                    end--;
                if (*end != '0')
                    break;
                if (end == first)
                    isNegative = 0;
                end--;
            }
        }
    }
    while (precision--)
        *out++ = '0';
    *out = 0;
    if (negative)
        *negative = isNegative != 0;
    return start;
}
#endif

// The SDK's va_arg for an int. Our name.
static inline int NextInt(VaList *args)
{
    char *next = (char *)args->mNext;
    args->mNext = next + 8;
    return *(int *)next;
}

// A number with one more digit after it. Our name.
static inline int AddDigit(int number, char c)
{
    number = number * 10 - '0';
    return number + c;
}

static inline bool IsDigit(char c) { return (u32)(c - '0') < 10; }

// Wii: parses the conversion that starts at `format`, a % sign. Returns where the text goes on.
// One it can't read comes back with the type 0.
// BUG: a width given as * goes into the precision.
const char *ReadFormat8(const char *format, FormatData *out, VaList **args)
{
    const char *p = format;
    FormatData data;
    char c = *++p;
    if (c == '%') {
        data.mType = c;
        *out = data;
        return p + 1;
    }
    for (;;) {
        switch (c) {
        case '-':
            data.mAlignment = 0;
            break;
        case '+':
            data.mSign = 2;
            break;
        case ' ':
            if (data.mSign != 2)
                data.mSign = 3;
            break;
        case '#':
            data.mAlternate = 1;
            break;
        case '0':
            if (data.mAlignment != 0)
                data.mAlignment = 2;
            break;
        default:
            goto width;
        }
        c = *++p;
    }
width:
    if (c == '*') {
        data.mPrecision = NextInt(*args);
        if (data.mPrecision < 0) {
            data.mAlignment = 0;
            data.mPrecision = -data.mPrecision;
        }
        c = *++p;
    } else {
        while (IsDigit(c)) {
            data.mWidth = AddDigit(data.mWidth, c);
            c = *++p;
        }
    }
    if (data.mWidth > 512)
        goto bad;
    if (c == '.') {
        c = *++p;
        if (c == '*') {
            data.mPrecision = NextInt(*args);
            if (data.mPrecision < 0)
                data.mPrecision = 0;
            c = *++p;
        } else {
            data.mPrecision = 0;
            while (IsDigit(c)) {
                data.mPrecision = AddDigit(data.mPrecision, c);
                c = *++p;
            }
        }
    }
    if (data.mPrecision > 512 && data.mPrecision != FormatData::NO_PRECISION)
        goto bad;
    {
        bool found;
        found = true;
        switch (c) {
        case 'h':
            if (p[1] == 'h') {
                p++;
                data.mModifier = 1;
                c = *p;
            } else {
                data.mModifier = 2;
            }
            break;
        case 'l':
            if (p[1] == 'l') {
                p++;
                data.mModifier = 4;
                c = *p;
            } else {
                data.mModifier = 3;
            }
            break;
        case 'j':
            data.mModifier = 5;
            break;
        case 'z':
            data.mModifier = 6;
            break;
        case 't':
            data.mModifier = 7;
            break;
        case 'L':
            data.mModifier = 8;
            break;
        case 'I':
            if (p[1] == '8') {
                p++;
                data.mModifier = 10;
                c = *p;
            } else if (p[1] == '1' && p[2] == '6') {
                p += 2;
                data.mModifier = 11;
                c = *p;
            } else if (p[1] == '3' && p[2] == '2') {
                p += 2;
                data.mModifier = 12;
                c = *p;
            } else if (p[1] == '6' && p[2] == '4') {
                p += 2;
                data.mModifier = 13;
                c = *p;
            } else if (p[1] == '1' && p[2] == '2' && p[3] == '8') {
                p += 3;
                data.mModifier = 14;
                c = *p;
            } else {
            bad:
                *out = data;
                return p + 1;
            }
            break;
        default:
            found = false;
            break;
        }
        if (found)
            c = *++p;
    }
    data.mType = c;
    switch (c) {
    case 'd':
    case 'i':
    case 'u':
    case 'b':
    case 'o':
    case 'x':
    case 'X':
        if (data.mPrecision == FormatData::NO_PRECISION)
            data.mPrecision = 1;
        else if (data.mAlignment == 2)
            data.mAlignment = 1;
        break;
    case 'g':
    case 'G':
        if (data.mPrecision == FormatData::NO_PRECISION)
            data.mPrecision = 1;
    case 'e':
    case 'E':
    case 'f':
    case 'F':
    case 'a':
    case 'A':
        if (data.mPrecision == FormatData::NO_PRECISION)
            data.mPrecision = 6;
        break;
    case 'p':
        data.mModifier = 12;
        data.mType = 'x';
        data.mPrecision = 1;
        data.mAlternate = 1;
        break;
    case 'c':
    case 'C':
    case 's':
    case 'S':
        if (data.mModifier == 2)
            data.mModifier = 1;
        else if (data.mModifier == 3)
            data.mModifier = 9;
        else if (c == 's' || c == 'c')
            data.mModifier = 1;
        else
            data.mModifier = 9;
        break;
    }
    *out = data;
    return p + 1;
}

#ifdef NON_MATCHING
// 16 of 166 words differ, all from one register: the game keeps two copies of the letter 'I', one
// for the test and one for the store, and we keep one. Tried: the character in a local of either
// width, else-if for the second test, and three loop shapes.
//
// Writes the text backwards from `end` and returns its start; 0 for a precision or a type it
// doesn't know.
char *WriteDouble(const FormatData &format, f32 value, char *end)
{
    char *result = 0;
    if (format.mPrecision <= 520) {
        char buffer[64];
        int point, negative;
        char *start = local_fcvt(value, format.mPrecision, &point, &negative, buffer);
        char *digits = start;
        for (; start < digits + 4; start++) {
            if (*start == 'n' || *start == 'N') {
                *--end = 0;
                if (format.mType >= 'a') {
                    *--end = 'n';
                    *--end = 'a';
                    *--end = 'n';
                } else {
                    *--end = 'N';
                    *--end = 'A';
                    *--end = 'N';
                }
                if (negative)
                    *--end = '-';
                return end;
            }
            if (*start == 'i' || *start == 'I') {
                *--end = 0;
                if (format.mType >= 'a') {
                    *--end = 'f';
                    *--end = 'n';
                    *--end = 'i';
                } else {
                    *--end = 'F';
                    *--end = 'N';
                    *--end = 'I';
                }
                if (negative)
                    *--end = '-';
                return end;
            }
        }
        start = end;
        *--start = 0;
        switch (format.mType) {
        case 'E':
        case 'F':
        case 'G':
        case 'e':
        case 'f':
        case 'g':
            int length;
            if (point > 0) {
                char *fraction = digits + point;
                length = strlen(fraction);
                start -= length;
                memcpy(start, fraction, length);
                *fraction = 0;
            }
            *--start = '.';
            length = strlen(digits);
            start -= length;
            memcpy(start, digits, length);
            if (negative)
                *--start = '-';
            else if (format.mSign == 2)
                *--start = '+';
            else if (format.mSign == 3)
                *--start = ' ';
            if (format.mAlignment == 1) {
                for (int count = end - start; count < format.mWidth; count++)
                    *--start = ' ';
            }
            result = start;
            break;
        }
    }
    return result;
}
#endif
