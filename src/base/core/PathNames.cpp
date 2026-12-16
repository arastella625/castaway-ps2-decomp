#include "base/core/PathNames.h"

// The characters a Windows file name cannot have become underscores.
// BUG: the copy gets no terminating zero.
char *CopyReplacingReserved(char *to, const char *from)
{
    char *out = to;
    for (; *from; from++, out++) {
        u8 c;
        switch (*from) {
        case '"':
        case '#':
        case '*':
        case '/':
        case ':':
        case '<':
        case '>':
        case '?':
        case '\\':
        case '|':
            c = '_';
            break;
        default:
            c = *from;
            break;
        }
        *out = c;
    }
    return to;
}

void SlashesToBackslashes(char *path)
{
    for (; *path; path++) {
        if (*path == '/')
            *path = '\\';
    }
}

void BackslashesToSlashes(char *path)
{
    for (; *path; path++) {
        if (*path == '\\')
            *path = '/';
    }
}
