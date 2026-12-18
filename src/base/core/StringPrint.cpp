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
