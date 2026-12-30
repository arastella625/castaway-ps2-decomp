#include "common/types.h"

// Wii: UCS2ToUTF8 (game/unity). A length of -1 takes a string and its terminator.
void UCS2ToUTF8(u16 *text, int length, char *out)
{
    if (length == -1) {
        u16 *end = text;
        length = 0;
        while (*end) {
            end++;
            length++;
        }
        length++;
    }
    for (int i = 0; i < length; i++) {
        if (*text < 0x80) {
            *out++ = (char)*text;
        } else if (*text < 0x800) {
            *out++ = 0xC0 | ((*text & 0x7C0) >> 6);
            *out++ = 0x80 | (*text & 0x3F);
        } else {
            *out++ = 0xE0 | ((*text & 0xF000) >> 12);
            *out++ = 0x80 | ((*text & 0xFC0) >> 6);
            *out++ = 0x80 | (*text & 0x3F);
        }
        text++;
    }
}

// Wii: CUCS2ToUTF8, the same with ActionMenu's argument types.
void CUCS2ToUTF8(const u16 *text, u32 size, char *utf8)
{
    UCS2ToUTF8((u16 *)text, size, utf8);
}
