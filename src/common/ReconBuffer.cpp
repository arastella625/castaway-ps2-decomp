#include "common/ReconBuffer.h"

#include "game/simulator/utility/BString.h"
#include "game/simulator/utility/BString2.h"
#include "game/simulator/utility/StringBuffer.h"
#include "game/simulator/utility/StringBuffer2.h"
#include "base/core/ewcs.h"
#include "game/simulator/utility/StringSet.h"

ReconBuffer::ReconBuffer(void *data, int size, Mode mode, bool compressed)
{
    mBuffer = (u8 *)data;
    field_0x4 = size;
    mPos = 0;
    field_0xc = mode;
    mSwap = compressed;
    field_0x14 = 0;
    mCompressed = 0;
    mStrings = 0;
    field_0x20 = 0;
    mBitCount = 0;
    mNextMark = 0;
}

ReconBuffer::~ReconBuffer()
{
    if (IsWriting() && mStrings)
        mStrings->Save();
    StringSet::DestroyInstance(mStrings);
    mStrings = 0;
}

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

// Wii: ReconFloat, Recon32 on the floats' bit patterns.
void ReconBuffer::ReconFloat(f32 *values, int count)
{
    if (mCompressed) {
        if (field_0xc == 1 || field_0xc == 2) {
            while (count-- > 0) {
                int value = *(int *)values;
                ReconCmprInt(&value, &scheme32);
                values++;
            }
        } else {
            while (count-- > 0) {
                int value;
                ReconCmprInt(&value, &scheme32);
                *(int *)values = value;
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

void ReconBuffer::ReconInt(int *values, int count)
{
    Recon32(values, count);
}

void ReconBuffer::ReadToNextMark()
{
    if (mCompressed)
        PadBits();
    if (field_0xc == 0)
        mPos = mNextMark;
}

// Wii: ReconMark. Writing, the mark before this one gets this one's offset and the next four
// bytes start empty; reading, the four bytes here are where the next mark is. Either way the
// four bytes are passed.
void ReconBuffer::ReconMark()
{
    if (mCompressed)
        PadBits();
    if (field_0xc != 2) {
        if (field_0xc == 1) {
            if (mNextMark != 0) {
                u8 *to = mBuffer + mNextMark;
                to[0] = ((u8 *)&mPos)[0];
                to[1] = ((u8 *)&mPos)[1];
                to[2] = ((u8 *)&mPos)[2];
                to[3] = ((u8 *)&mPos)[3];
                if (mSwap)
                    Swizzle4(to);
            }
            mNextMark = mPos;
            u8 *mark = mBuffer + mPos;
            mark[0] = 0;
            mark[1] = 0;
            mark[2] = 0;
            mark[3] = 0;
        } else {
            u8 *from = &mBuffer[mPos];
            u8 *to = (u8 *)&mNextMark;
            *to++ = *from++;
            *to++ = *from++;
            *to++ = *from++;
            *to++ = *from++;
            if (mSwap)
                Swizzle4(&mNextMark);
        }
    }
    mPos += 4;
}

// Wii: ReconString. With a string set the text goes there, by a number counted up from 1; without
// one it is in the buffer, padded to an even length.
void ReconBuffer::ReconString(BString &string)
{
    if (field_0x14) {
        int index = ++field_0x20;
        if (field_0xc != 2) {
            if (field_0xc == 1) {
                mStrings->SetString(index, string.c_str(), -1);
            } else {
                const char *text = mStrings->GetString(index, -1);
                string = text ? text : "";
            }
        }
    } else {
        if (mCompressed)
            PadBits();
        if (field_0xc != 2) {
            if (field_0xc == 0)
                string = (const char *)mBuffer + mPos;
            else if (field_0xc == 1)
                strcpy((char *)mBuffer + mPos, string.c_str());
        }
        mPos += string.length() + 1;
        if (mPos & 1)
            mPos++;
    }
}

void ReconBuffer::ReconString(StringBuffer &string)
{
    if (field_0x14) {
        int index = ++field_0x20;
        if (field_0xc != 2) {
            if (field_0xc == 1) {
                mStrings->SetString(index, string.c_str(), -1);
            } else {
                string.copy(mStrings->GetString(index, -1));
            }
        }
    } else {
        if (mCompressed)
            PadBits();
        if (field_0xc != 2) {
            if (field_0xc == 0)
                string.copy((const char *)mBuffer + mPos);
            else if (field_0xc == 1)
                strcpy((char *)mBuffer + mPos, string.c_str());
        }
        mPos += string.length() + 1;
        if (mPos & 1)
            mPos++;
    }
}

// The wide text begins with 0xFFFE, or 0xFEFF in the other byte order; without one it is plain
// characters.
void ReconBuffer::ReconString(StringBuffer2 &string)
{
    if (field_0x14) {
        int index = ++field_0x20;
        if (field_0xc != 2) {
            if (field_0xc == 1)
                mStrings->SetString(index, string.c_str(), -1);
            else
                string.assignDebug(mStrings->GetString(index, -1));
        }
    } else {
        if (mCompressed)
            PadBits();
        if (mPos & 1)
            mPos = (mPos + 1) & ~1;
        if (field_0xc == 2) {
            mPos += (string.length() + 2) * 2;
        } else if (field_0xc == 0) {
            const u16 *text = (const u16 *)((char *)mBuffer + mPos);
            if (*text == 0xfffe) {
                string.copy(text + 1);
                mPos += (string.length() + 2) * 2;
            } else if (*text == 0xfeff) {
                string.copy(text + 1);
                mPos += (string.length() + 2) * 2;
            } else {
                string.assignDebug((const char *)text);
                mPos += string.length() + 1;
            }
        } else if (field_0xc == 1) {
            u16 *text = (u16 *)((char *)mBuffer + mPos);
            *text++ = 0xfffe;
            ewcscpy(text, string.c_str());
            mPos += (string.length() + 2) * 2;
        }
        if (mPos & 1)
            mPos++;
    }
}

// The text can also be in the other byte order here: each character is then turned round. Plain
// characters are read when the mark is missing or the position is odd.
void ReconBuffer::ReconString(BString2 &string)
{
    if (field_0x14) {
        int index = ++field_0x20;
        if (field_0xc != 2) {
            if (field_0xc == 1) {
                mStrings->SetString(index, string.c_str(), -1);
            } else {
                const char *text = mStrings->GetString(index, -1);
                string.assignDebug(text ? text : "");
            }
        }
    } else {
        if (mCompressed)
            PadBits();
        if (mPos & 1)
            mPos = (mPos + 1) & ~1;
        if (field_0xc == 2) {
            mPos += (string.length() + 2) * 2;
        } else if (field_0xc == 0) {
            const u16 *text = (const u16 *)((char *)mBuffer + mPos);
            int odd = (u32)text & 1;
            if (!odd && *text == 0xfffe) {
                string = text + 1;
                mPos += (string.length() + 2) * 2;
            } else if (!odd && *text == 0xfeff) {
                string = text + 1;
                u32 length = string.length();
                mPos += (length + 2) * 2;
                for (u32 i = 0; i < length; i++) {
                    u16 c = string[i];
                    u8 *bytes = (u8 *)&c;
                    u8 first = bytes[0];
                    bytes[0] = bytes[1];
                    bytes[1] = first;
                    string[i] = c;
                }
            } else {
                string.assignDebug((const char *)mBuffer + mPos);
                mPos += string.length() + 1;
            }
        } else if (field_0xc == 1) {
            if (mPos & 1)
                mPos++;
            u16 *text = (u16 *)((char *)mBuffer + mPos);
            *text++ = 0xfffe;
            ewcscpy(text, string.c_str());
            mPos += (string.length() + 2) * 2;
        }
        if (mPos & 1)
            mPos++;
    }
}
