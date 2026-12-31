#include "game/level/BitArray2D.h"

void BitArray2D::Deallocate()
{
    if (mBits) {
        delete[] mBits;
        mBits = 0;
    }
    Initialize();
}
