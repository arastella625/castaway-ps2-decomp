#include "common/ReconBuffer.h"

// Wii: dumpFile, a log of every field streamed. Nothing in the game opens it.
extern void *dumpFile; // 0x4923BC
extern "C" int fprintf(void *file, const char *format, ...);

// Streams the low `bits` bits of the value, the highest first. mPos counts the bytes begun, and
// mBitCount is the bit just streamed: 0 when the next one begins a byte.
void ReconBuffer::ReconBits(int bits, int *value)
{
    if (dumpFile && !IsReading())
        fprintf(dumpFile, "bit %d, %d at %d:%d\n", bits, *value, mPos, mBitCount);
    if (field_0xc == kCount) {
        while (bits >= 8) {
            mPos++;
            bits -= 8;
        }
        while (bits > 0) {
            if (mBitCount == 0) {
                mBitCount = 0x80;
                mPos++;
            }
            mBitCount /= 2;
            bits--;
        }
    } else if (field_0xc == kWrite) {
        u32 mask = 1 << (bits - 1);
        u8 *at = mBuffer + mPos - 1;
        u32 bit = mBitCount;
        while (mask) {
            if (bit == 0) {
                *++at = 0;
                bit = 0x80;
            }
            if (*value & mask)
                *at |= bit;
            mask >>= 1;
            bit >>= 1;
        }
        mBitCount = bit;
        mPos = at - mBuffer + 1;
    } else {
        u32 mask = 1 << (bits - 1);
        u8 *at = mBuffer + mPos - 1;
        u32 bit = mBitCount;
        *value = 0;
        while (mask) {
            if (bit == 0) {
                at++;
                bit = 0x80;
            }
            if (*at & bit)
                *value |= mask;
            mask >>= 1;
            bit >>= 1;
        }
        mBitCount = bit;
        mPos = at - mBuffer + 1;
    }
}
