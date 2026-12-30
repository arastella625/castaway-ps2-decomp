#include "common/types.h"

// EA's BIG archive header, big-endian. The format is one of 0xC0FB (1), "BIGF" (2), or "BIG" and
// any fourth letter (3). Our name; the Wii inlines it everywhere.
int BIG_format(const void *data);          // 0x45CAB0
int BIG_sizeofheader(const void *data);    // 0x45CB30
int BIG_debuginfo(const void *data, int *version, u32 *value); // 0x45CBC0
int BIG_count(const void *data);           // 0x45D3A8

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
