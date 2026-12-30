#ifndef BASE_CORE_EBITARRAYINLINE_H
#define BASE_CORE_EBITARRAYINLINE_H

// EBitArray's destructor as an inline, for the subclass whose destructor inlines it
// (ERAnimBitArray's at 0x4501F8). base/core/EBitArray.cpp keeps the out-of-line copy and does not
// include this.
#include "base/core/EBitArray.h"

inline EBitArray::~EBitArray()
{
    Deallocate();
}

#endif
