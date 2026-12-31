#ifndef COMMON_FASTSQRT_H
#define COMMON_FASTSQRT_H

#include "common/types.h"

// Wii: fastsqrtf(float). On PS2 it is a bare sqrt.s, where GCC's own sqrtf builtin adds a NaN test
// and a fallback call. The name is the Wii's.
// It is volatile: EMat4::GetHPR matches only that way. The Apt library is separate and has its own,
// which isn't volatile (AptMathObj::sMethod_sqrt).
static inline f32 fastsqrtf(f32 x)
{
    __asm__ __volatile__("sqrt.s %0,%0" : "=f"(x) : "0"(x));
    return x;
}

#endif
