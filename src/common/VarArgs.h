#ifndef COMMON_VARARGS_H
#define COMMON_VARARGS_H

#include "common/types.h"

// The va_list this SDK's stdarg.h gives a function with an ellipsis, read from Sprintf
// (0x3D6990). The compiler itself saves the rest of the integer registers, and every other
// float register from f12 on; the header then stores all eight float registers, last one first,
// with inline assembly.
struct VaList {
    void *mNext;    // 0x00  the next integer argument, in the caller-saved block
    f32 mFloats[8]; // 0x04  f19 down to f12
    int mFloatLeft; // 0x24  7, then counts down
};

#define VA_START(args, last)                                                                     \
    do {                                                                                         \
        VaList *ap = &(args);                                                                    \
        ap->mNext = (char *)__builtin_next_arg(last) - (8 - __builtin_args_info(2)) * 8;         \
        __asm__ __volatile__("swc1 $f19,4(%0)\n\tswc1 $f18,8(%0)\n\tswc1 $f17,12(%0)\n\t"       \
                             "swc1 $f16,16(%0)\n\tswc1 $f15,20(%0)\n\tswc1 $f14,24(%0)\n\t"     \
                             "swc1 $f13,28(%0)\n\tswc1 $f12,32(%0)"                              \
                             : : "r"(ap) : "memory");                                            \
        ap->mFloatLeft = 7;                                                                      \
    } while (0)

#endif
