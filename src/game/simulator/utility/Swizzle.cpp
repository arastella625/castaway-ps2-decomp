#include "common/ReconBuffer.h"

// Wii: Swizzle4 and Swizzle2, the byte swaps ReconBuffer uses for the other byte order. The
// four-byte swap swaps each half, then the halves.
void Swizzle4(void *p)
{
    s16 *halves = (s16 *)p;
    s16 copy[2];
    int low = halves[0];
    int high = halves[1];
    copy[0] = low;
    copy[1] = high;
    Swizzle2(&copy[0]);
    Swizzle2(&copy[1]);
    halves[0] = copy[1];
    halves[1] = copy[0];
}

void Swizzle2(void *p)
{
    char *bytes = (char *)p;
    char first = bytes[0];
    char second = bytes[1];
    bytes[1] = first;
    bytes[0] = second;
}
