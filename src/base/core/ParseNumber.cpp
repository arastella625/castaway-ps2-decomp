#include "common/types.h"

// Wii names. Each skips white space and takes an optional minus sign and decimal digits.

static inline bool IsSpace(char c)
{
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f')
        return true;
    return false;
}

int AtoI(const char *text)
{
    int value = 0;
    int sign = 1;
    while (IsSpace(*text))
        text++;
    if (*text == '-') {
        sign = -1;
        text++;
    }
    char c = *text;
    for (;;) {
        if (c < '0')
            break;
        if (c > '9')
            break;
        text++;
        value = value * 10 + (c - '0');
        c = *text;
    }
    return value * sign;
}

// `end`, if given, is set to the first character not read.
f32 local_atof(const char *text, const char **end)
{
    f32 value = 0.0f;
    f32 sign = 1.0f;
    while (IsSpace(*text))
        text++;
    if (*text == '-') {
        sign = -1.0f;
        text++;
    }
    char c = *text;
    for (;;) {
        if (c < '0')
            break;
        if (c > '9')
            break;
        text++;
        value = value * 10.0f + (c - '0');
        c = *text;
    }
    if (*text == '.') {
        f32 scale = 0.1f;
        text++;
        c = *text;
        for (;;) {
            if (c < '0')
                break;
            if (c > '9')
                break;
            text++;
            value += scale * (c - '0');
            scale *= 0.1f;
            c = *text;
        }
    }
    if (end)
        *end = text;
    return value * sign;
}
