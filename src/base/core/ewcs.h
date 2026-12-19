#ifndef BASE_CORE_EWCS_H
#define BASE_CORE_EWCS_H

#include "common/types.h"

// Wii base/core: the C string functions for the game's 16-bit characters. ewcsncpy is
// declared in common/EGlobal.h, where its callers found it.
// unsigned: MMUTarget::GetLotListItemName computes (ewcslen + 1) << 1 with no widening and no
// reassociation into len * 2 + 2, which only a 32-bit unsigned result gives.
unsigned int ewcslen(const u16 *text);
int ewcscmp(const u16 *a, const u16 *b);
u16 *ewcscpy(u16 *to, const u16 *from);
int ewcsncmp(const u16 *a, const u16 *b, int count);
const u16 *ewcschr(const u16 *text, u16 c);
const u16 *ewcsstr(const u16 *text, const u16 *find);
u16 *ewcscat(u16 *to, const u16 *from);
// Widens the characters of `from` into `to`, at most `size` - 1 of them, and ends it.
// Returns the number copied.
unsigned int CopyCharStrToWString(const char *from, u16 *to, unsigned int size);
// The other way, keeping the low byte of each character (BString::assignDebug). The return
// type is a guess.
unsigned int CopyWStringToCharStr(const u16 *from, char *to, unsigned int size);
// Writes `value` in decimal as 16-bit characters, zero-padded to `width` digits if non-zero.
unsigned int IntToWString(int value, u16 *to, unsigned int size, int width);

#endif
