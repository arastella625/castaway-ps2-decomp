#include "common/types.h"
#include "game/simulator/utility/BString2.h"
#include "game/simulator/utility/StackString.h"

// The C library's isdigit, as its header's macro reads the table.
extern "C" const char _ctype_[];
#define CTYPE_ISDIGIT(c) ((_ctype_ + 1)[(int)(c)] & 4)

int AtoI(const char *text); // 0x3E0188

// Finds a dialog text's token with its numbers: "name", "name:3" or "name:3:4" (a comma does for
// the second colon). Returns where it starts, npos without one, and how long it is; a number
// that isn't there is -1. The search starts at from.
u32 ParseOneString(const BString2 &text, const BString2 &token, u32 from, int *length, int *first,
    int *second)
{
    u32 start = text.find(token, from);
    if (start == 0xffffffff)
        return 0xffffffff;
    int at = start + token.length();
    int end = text.length();
    *first = -1;
    *second = -1;
    if (at < end && text[at] == ':') {
        at++;
        StackString<16> number;
        while (at < end && text[at] < 0x100 && CTYPE_ISDIGIT(text[at])) {
            number.appendChar(text[at]);
            at++;
        }
        if (number.length())
            *first = AtoI(number.c_str());
        if (at < end && (text[at] == ':' || text[at] == ',')) {
            at++;
            number.erase();
            while (at < end && text[at] < 0x100 && CTYPE_ISDIGIT(text[at])) {
                number.appendChar(text[at]);
                at++;
            }
            if (number.length())
                *second = AtoI(number.c_str());
        }
    }
    *length = at - start;
    return start;
}
