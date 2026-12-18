#ifndef BASE_CORE_PATHNAMES_H
#define BASE_CORE_PATHNAMES_H

#include "common/types.h"

// Our names: the Wii has none of these.
char *CopyReplacingReserved(char *to, const char *from); // 0x3DD1F8
void SlashesToBackslashes(char *path);                   // 0x3DEE00
void BackslashesToSlashes(char *path);                   // 0x3DEE40

#endif
