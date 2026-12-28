#include "common/types.h"

// Words when both ends and the size allow it, otherwise bytes.
extern "C" void *memcpy(void *to, const void *from, unsigned int size)
{
    if (!size)
        return to;
    if (!(((u32)to | (u32)from | size) & 3)) {
        u32 *out = (u32 *)to;
        const u32 *in = (const u32 *)from;
        size >>= 2;
        do {
            *out++ = *in++;
        } while (--size);
    } else {
        u8 *out = (u8 *)to;
        const u8 *in = (const u8 *)from;
        do {
            *out++ = *in++;
        } while (--size);
    }
    return to;
}
