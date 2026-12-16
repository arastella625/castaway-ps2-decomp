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

// The checksum of a symbol name. With an id it carries on from that checksum, so the id of
// "NAME_GAME" comes from NAME's id and "_GAME". A name that starts with a digit gets an
// underscore in front.
u32 EChecksum::ComputeSymbol(const char *suffix, u32 id)
{
    u32 crc = 0xFFFFFFFF;
    if (id)
        crc = ~id;
    else if (*suffix >= '0' && *suffix <= '9')
        crc = (crc >> 8) ^ m_table[(crc & 0xFF) ^ '_'];
    while (*suffix) {
        char c = *suffix;
        if (c >= 'a' && c <= 'z')
            c -= 0x20;
        else if (!(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9'))
            c = '_';
        crc = (crc >> 8) ^ m_table[(crc & 0xFF) ^ c];
        suffix++;
    }
    return ~crc;
}
