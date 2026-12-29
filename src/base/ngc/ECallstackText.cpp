#include "common/types.h"
#include "common/StringFunctions.h"

// Writes addresses as "0x%08x" with tabs between, while 12 characters are left, and returns how
// many it wrote. The error screen (0x3C4B50) lists the calls with it. Name ours.
int FormatAddresses(const u32 *addresses, u32 count, char *text, u32 left)
{
    char *start = text;
    for (u32 i = 0; i < count && left >= 12; i++) {
        if (i != 0) {
            *text++ = '\t';
            left--;
        }
        Sprintf(text, "0x%08x", addresses[i]);
        text += 10;
        left -= 10;
    }
    return text - start;
}
