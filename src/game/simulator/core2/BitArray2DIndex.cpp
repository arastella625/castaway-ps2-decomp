#include "game/level/BitArray2D.h"

void BitArray2D::IndexAndMask(u8 x, u8 y, u32 &index, u8 &mask) const
{
    u8 column = x - mX;
    u8 row = y - mY;
    mask = 1 << (column & 7);
    index = row * mRowSize + (column >> 3);
}
