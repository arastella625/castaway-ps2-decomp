#ifndef GAME_LEVEL_BITARRAY2D_H
#define GAME_LEVEL_BITARRAY2D_H

#include "common/types.h"

// Wii: BitArray2D, a bit for each tile of a rectangle of the lot. Field names ours.
class BitArray2D {
public:
    u8 mX;        // 0x00
    u8 mY;        // 0x01
    u8 mWidth;    // 0x02
    u8 mHeight;   // 0x03
    u8 *mBits;    // 0x04
    int mRowSize; // 0x08  bytes
    int mSize;    // 0x0c  bytes. Only cleared in the code read so far

    // Wii's names, all.
    ~BitArray2D() { Deallocate(); }
    void Deallocate(); // 0x192088
    void Initialize()
    {
        mX = 0;
        mY = 0;
        mWidth = 0;
        mHeight = 0;
        mRowSize = 0;
        mSize = 0;
        mBits = 0;
    }
    // The first column and row past the end.
    u8 GetXSize() const { return mX + mWidth; }
    u8 GetYSize() const { return mY + mHeight; }
    void IndexAndMask(u8 x, u8 y, u32 &index, u8 &mask) const; // 0x1D9D78
    // False outside the rectangle.
    int Get(u8 x, u8 y) const
    {
        if (x >= mX && x < GetXSize() && y >= mY && y < GetYSize()) {
            u32 index;
            u8 mask;
            IndexAndMask(x, y, index, mask);
            return (mBits[index] & mask) == mask;
        }
        return 0;
    }
};

#endif
