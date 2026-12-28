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

#ifdef NON_MATCHING
extern "C" unsigned int strlen(const char *text);

// Wii: FormatData, one parsed printf conversion. Field names ours, from what ReadFormat8
// (0x3D5728) and WriteDouble do with them.
struct FormatData {
    int mAlignment;    // 0x00  1 right (the default)
    int mSign;         // 0x04  2 '+' before a positive number, 3 a space
    int field_0x8;     // 0x08
    int mWidth;        // 0x0c
    int mPrecision;    // 0x10  0x7FFFFFFF when not given
    int field_0x14;    // 0x14
    int mType;         // 0x18  the conversion's letter
};

// Wii: the digits of a number, its decimal point's place and its sign.
char *local_fcvt(f32 value, int precision, int *point, int *negative, char *buffer); // 0x3D5330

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
