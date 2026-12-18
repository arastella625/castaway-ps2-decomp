#include "base/core/EBitArray.h"
#include "base/core/EVisInfoDecomp.h"

void EVisInfoDecomp::Init(EBitArray *bits, int start)
{
    mBits = bits;
    mStart = start;
}

bool EVisInfoDecomp::GetFrame(f32 frame)
{
    return mBits->GetBit(mStart + (int)frame);
}
