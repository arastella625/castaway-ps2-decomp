#include "common/types.h"
#include "common/eastl.h"

// EA's BIG archive header, big-endian. The format is one of 0xC0FB (1), "BIGF" (2), or "BIG" and
// any fourth letter (3). Our name; the Wii inlines it everywhere.
int BIG_format(const void *data);          // 0x45CAB0
int BIG_sizeofheader(const void *data);    // 0x45CB30
int BIG_debuginfo(const void *data, int *version, u32 *value); // 0x45CBC0
int BIG_count(const void *data);           // 0x45D3A8
const char *BIG_locateentryz(const void *data, const char *name, int *index, int *offset,
                             int *size); // 0x45CCF0
const char *BIG_locateentry(const void *data, const char *name, int *index, int *offset,
                            int *size); // 0x4641F0

inline u32 Get32(const u8 *p)
{
    return p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
}

inline u32 Get16(const u8 *p)
{
    return p[0] << 8 | p[1];
}

int BIG_format(const void *data)
{
    const u8 *p = (const u8 *)data;
    int format = 0;
    if (Get16(p) == 0xC0FB)
        format = 1;
    else if (Get32(p) == 0x42494746)
        format = 2;
    else if ((Get32(p) & 0xFFFFFF00) == 0x42494700)
        format = 3;
    return format;
}

int BIG_sizeofheader(const void *data)
{
    const u8 *p = (const u8 *)data;
    int size = 0;
    switch (BIG_format(p)) {
    case 1:
        size = Get16(p + 2) + 4;
        break;
    case 2:
    case 3:
        size = Get32(p + 12);
        break;
    }
    return size;
}

#define IS_LETTER(c) (((c) >= 'A' && (c) <= 'Z') || ((c) >= 'a' && (c) <= 'z'))
#define IS_DIGIT(c) ((c) >= '0' && (c) <= '9')

// Eight bytes before the end of the header: a letter, a three-digit version and a number.
// Returns 8 when they are there.
int BIG_debuginfo(const void *data, int *version, u32 *value)
{
    const u8 *p = (const u8 *)data;
    int size = 0;
    p += BIG_sizeofheader(p);
    const u8 *info = p - 8;
    if (IS_LETTER(info[0]) && IS_DIGIT(info[1]) && IS_DIGIT(info[2]) && IS_DIGIT(info[3])) {
        size = 8;
        if (version)
            *version = ((char)info[1] - '0') * 100 + ((char)info[2] - '0') * 10 + ((char)info[3] - '0');
        if (value)
            *value = Get32(p - 4);
    }
    return size;
}

static inline u32 GetSized(const u8 *p, int size)
{
    if (size == 1)
        return p[0];
    if (size == 2)
        return Get16(p);
    if (size == 3)
        return p[0] << 16 | p[1] << 8 | p[2];
    if (size == 4)
        return Get32(p);
    return 0;
}

static inline unsigned long GetSized64(const u8 *p, int size)
{
    if (size <= 4)
        return GetSized(p, size);
    return (unsigned long)GetSized(p, size - 4) << 32 | Get32(p + size - 4);
}

extern "C" const char _ctype_[];

static inline int ToLower(int c)
{
    return (_ctype_ + 1)[c] & 1 ? c + ('a' - 'A') : c;
}

static inline int CompareNoCase(const char *a, const char *b)
{
    int difference = ToLower(*a) - ToLower(*b);
    while (difference == 0 && *a) {
        b++;
        a++;
        difference = ToLower(*a) - ToLower(*b);
    }
    return difference;
}

// Finds an entry by name, or by index when `name` is null, and returns the entry's name; 0 for
// none.
const char *BIG_locateentryz(const void *data, const char *name, int *index, int *offset, int *size)
{
    const u8 *p = (const u8 *)data;
    int i = 0;
    const u8 *entry = p + 16;
    int sizeSize = 4;
    int debugSize = BIG_debuginfo(p, 0, 0);
    const u8 *end = p + BIG_sizeofheader(p) - debugSize;
    int offsetSize = 4;
    switch (BIG_format(p)) {
    case 2:
        break;
    case 3:
        sizeSize = (char)p[3] - '0';
        offsetSize = sizeSize;
        if (sizeSize > 4)
            sizeSize = 4;
        break;
    case 1:
        entry = p + 6;
        offsetSize = 3;
        sizeSize = 3;
        break;
    }
    if (name) {
        while (entry < end) {
            const char *entryName = (const char *)entry + offsetSize + sizeSize;
            if (CompareNoCase(entryName, name) == 0) {
                if (offset)
                    *offset = GetSized64(entry, offsetSize);
                if (size)
                    *size = GetSized(entry + offsetSize, sizeSize);
                if (index)
                    *index = i;
                return entryName;
            }
            i++;
            entry = (const u8 *)entryName + strlen(entryName) + 1;
        }
    } else {
        while (entry < end) {
            const char *entryName = (const char *)entry + offsetSize + sizeSize;
            if (i == *index) {
                if (offset)
                    *offset = GetSized64(entry, offsetSize);
                if (size)
                    *size = GetSized(entry + offsetSize, sizeSize);
                return entryName;
            }
            i++;
            entry = (const u8 *)entryName + strlen(entryName) + 1;
        }
    }
    if (offset)
        *offset = 0;
    if (size)
        *size = 0;
    return 0;
}

const char *BIG_locateentry(const void *data, const char *name, int *index, int *offset, int *size)
{
    return BIG_locateentryz(data, name, index, offset, size);
}

int BIG_count(const void *data)
{
    const u8 *p = (const u8 *)data;
    int count = 0;
    switch (BIG_format(p)) {
    case 1:
        count = Get16(p + 4);
        break;
    case 2:
    case 3:
        count = Get32(p + 8);
        break;
    }
    return count;
}
