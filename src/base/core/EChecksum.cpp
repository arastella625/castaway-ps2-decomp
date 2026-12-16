#include "game/cas/CasUtils.h"

// The usual CRC-32 (the table's polynomial is 0xEDB88320), starting from all ones and inverted at the end.
u32 EChecksum::Compute(const void *data, int size)
{
    const u8 *p = (const u8 *)data;
    u32 crc = 0xFFFFFFFF;
    while (size--)
        crc = (crc >> 8) ^ m_table[(crc & 0xFF) ^ *p++];
    return ~crc;
}

u32 EChecksum::Compute(const char *text)
{
    u32 crc = 0xFFFFFFFF;
    while (*text)
        crc = (crc >> 8) ^ m_table[(crc & 0xFF) ^ *text++];
    return ~crc;
}
