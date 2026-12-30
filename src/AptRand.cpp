#include "Apt.h"

// The Mersenne Twister, as in Shawn Cokus's version of it (the seed 4357 when none was given,
// the 69069 generator to fill the state). Only the names are Apt's.
#define RAND_N 624
#define RAND_M 397
#define RAND_HIGH_BIT(u) ((u) & 0x80000000)
#define RAND_LOW_BIT(u) ((u) & 1)
#define RAND_LOW_BITS(u) ((u) & 0x7FFFFFFF)
#define RAND_MIX(u, v) (RAND_HIGH_BIT(u) | RAND_LOW_BITS(v))
#define RAND_K 0x9908B0DF

extern unsigned int s_RandState[RAND_N + 1]; // 0x5299C8
extern unsigned int *s_RandNext;             // 0x5299C0
extern int s_RandLeft;                       // 0x49EB24: -1 before the first number

void AptSeedRand(unsigned int seed);

unsigned int _randReloadMersenneTwister()
{
    unsigned int *p0 = s_RandState;
    unsigned int *p2 = s_RandState + 2;
    unsigned int *pM = s_RandState + RAND_M;
    unsigned int s0, s1;
    int j;

    if (s_RandLeft < -1)
        AptSeedRand(4357);
    s_RandLeft = RAND_N - 1;
    s_RandNext = s_RandState + 1;
    for (s0 = s_RandState[0], s1 = s_RandState[1], j = RAND_N - RAND_M + 1; --j; s0 = s1, s1 = *p2++)
        *p0++ = *pM++ ^ (RAND_MIX(s0, s1) >> 1) ^ (RAND_LOW_BIT(s1) ? RAND_K : 0);
    for (pM = s_RandState, j = RAND_M; --j; s0 = s1, s1 = *p2++)
        *p0++ = *pM++ ^ (RAND_MIX(s0, s1) >> 1) ^ (RAND_LOW_BIT(s1) ? RAND_K : 0);
    s1 = s_RandState[0];
    *p0 = *pM ^ (RAND_MIX(s0, s1) >> 1) ^ (RAND_LOW_BIT(s1) ? RAND_K : 0);
    s1 ^= s1 >> 11;
    s1 ^= (s1 << 7) & 0x9D2C5680;
    s1 ^= (s1 << 15) & 0xEFC60000;
    return s1 ^ (s1 >> 18);
}

unsigned int AptRand()
{
    unsigned int y;
    if (--s_RandLeft < 0)
        return _randReloadMersenneTwister();
    y = *s_RandNext++;
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    return y ^ (y >> 18);
}

#ifdef NON_MATCHING
// 18 words, the game has 19: a nop that pads the short loop to seven instructions. Matches when
// Apt's files are assembled with GNU as.
void AptSeedRand(unsigned int seed)
{
    unsigned int x = seed | 1;
    unsigned int *s = s_RandState;
    int j;
    for (s_RandLeft = 0, *s++ = x, j = RAND_N; --j; *s++ = x *= 69069)
        ;
}
#endif
