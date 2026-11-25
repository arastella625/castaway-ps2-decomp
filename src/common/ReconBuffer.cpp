#include "common/ReconBuffer.h"

// Wii: Recon8. Compressed, each value goes through ReconCmprInt as an int; otherwise the bytes
// are copied between the buffer and the values (mode 0 reads, 1 writes) or only counted
// (mode 2).
void ReconBuffer::Recon8(s8 *values, int count)
{
    if (mCompressed) {
        if (field_0xc == 1 || field_0xc == 2) {
            while (count-- > 0) {
                int value = *values;
                ReconCmprInt(&value, &scheme8);
                values++;
            }
        } else {
            while (count-- > 0) {
                int value;
                ReconCmprInt(&value, &scheme8);
                *values = value;
                values++;
            }
        }
    } else if (field_0xc == 2) {
        mPos += count;
    } else {
        u8 *from;
        u8 *to;
        if (field_0xc == 0) {
            to = (u8 *)values;
            from = mBuffer + mPos;
        } else {
            to = mBuffer + mPos;
            from = (u8 *)values;
        }
        while (count-- > 0) {
            *to++ = *from++;
            mPos++;
        }
    }
}

// The same body inlined, as ReconBool has it in its own file on PS2. Inlined, the copy's
// pointers take the game's registers only when from is assigned before to in each branch;
// out of line, what matters is that from is declared first. Recon8 calling this inline is
// 47 words off, so it keeps its own body.
inline void ReconBuffer::Recon8Inline(s8 *values, int count)
{
    if (mCompressed) {
        if (field_0xc == 1 || field_0xc == 2) {
            while (count-- > 0) {
                int value = *values;
                ReconCmprInt(&value, &scheme8);
                values++;
            }
        } else {
            while (count-- > 0) {
                int value;
                ReconCmprInt(&value, &scheme8);
                *values = value;
                values++;
            }
        }
    } else if (field_0xc == 2) {
        mPos += count;
    } else {
        u8 *from;
        u8 *to;
        if (field_0xc == 0) {
            from = mBuffer + mPos;
            to = (u8 *)values;
        } else {
            from = (u8 *)values;
            to = mBuffer + mPos;
        }
        while (count-- > 0) {
            *to++ = *from++;
            mPos++;
        }
    }
}

// Wii: ReconBool, through Recon8 on a byte copy. A bool is a word here: lw and sw.
void ReconBuffer::ReconBool(bool *value)
{
    s8 byte = *value;
    Recon8Inline(&byte, 1);
    *value = byte != 0;
}

// Wii: Recon16. As Recon8, two bytes a value, swapped when +0x10 is set.
void ReconBuffer::Recon16(s16 *values, int count)
{
    if (mCompressed) {
        if (field_0xc == 1 || field_0xc == 2) {
            while (count-- > 0) {
                int value = *values;
                ReconCmprInt(&value, &scheme16);
                values++;
            }
        } else {
            while (count-- > 0) {
                int value;
                ReconCmprInt(&value, &scheme16);
                *values = value;
                values++;
            }
        }
    } else if (field_0xc == 2) {
        mPos += count * 2;
    } else {
        u8 *from;
        u8 *to;
        if (field_0xc == 0) {
            to = (u8 *)values;
            from = mBuffer + mPos;
        } else {
            to = mBuffer + mPos;
            from = (u8 *)values;
        }
        while (count-- > 0) {
            if (mSwap) {
                to[0] = from[1];
                to[1] = from[0];
                from += 2;
                to += 2;
            } else {
                *to++ = *from++;
                *to++ = *from++;
            }
            mPos += 2;
        }
    }
}

// Wii: Recon32. As Recon16, four bytes a value.
void ReconBuffer::Recon32(int *values, int count)
{
    if (mCompressed) {
        if (field_0xc == 1 || field_0xc == 2) {
            while (count-- > 0) {
                int value = *values;
                ReconCmprInt(&value, &scheme32);
                values++;
            }
        } else {
            while (count-- > 0) {
                int value;
                ReconCmprInt(&value, &scheme32);
                *values = value;
                values++;
            }
        }
    } else if (field_0xc == 2) {
        mPos += count * 4;
    } else {
        u8 *from;
        u8 *to;
        if (field_0xc == 0) {
            to = (u8 *)values;
            from = mBuffer + mPos;
        } else {
            to = mBuffer + mPos;
            from = (u8 *)values;
        }
        while (count-- > 0) {
            if (mSwap) {
                to[0] = from[3];
                to[1] = from[2];
                to[2] = from[1];
                to[3] = from[0];
                from += 4;
                to += 4;
            } else {
                *to++ = *from++;
                *to++ = *from++;
                *to++ = *from++;
                *to++ = *from++;
            }
            mPos += 4;
        }
    }
}
