#include "engine/effects/EffectsManager.h"

namespace Effects {

// A sine and a cosine at the start of a step, and how much each changes over it. Names ours.
struct SinCosStep {
    f32 mSin;      // 0x0
    f32 mSinDelta; // 0x4
    f32 mCos;      // 0x8
    f32 mCosDelta; // 0xc
};

extern SinCosStep *s_pSinCosTable; // 0x49FE1C  Wii name: 18 steps for a quarter turn

// SinCosf below, inlined in this file's others. Radians.
static inline void SinCosfInline(f32 angle, f32 &sine, f32 &cosine)
{
    f32 turns = angle * 0.63661977f;
    int quarter = (int)turns;
    f32 part = turns - (f32)quarter;
    quarter &= 3;
    if (part < 0.0f) {
        part += 1.0f;
        quarter--;
    }
    f32 steps = part * 18.0f;
    int index = (int)steps;
    f32 rest = steps - (f32)index;
    const SinCosStep &step = s_pSinCosTable[index];
    f32 s = step.mSin + rest * step.mSinDelta;
    f32 c = step.mCos + rest * step.mCosDelta;
    switch (quarter) {
    case 0:
        sine = s;
        cosine = c;
        break;
    case 1:
        sine = c;
        cosine = -s;
        break;
    case 2:
        sine = -s;
        cosine = -c;
        break;
    default:
        sine = -c;
        cosine = s;
        break;
    }
}

// Wii's name.
void SinCosf(f32 angle, f32 &sine, f32 &cosine)
{
    if (angle == 0.0f) {
        sine = 0.0f;
        cosine = 1.0f;
        return;
    }
    SinCosfInline(angle, sine, cosine);
}

// Wii's name. The rotation's three rows from its angles about y, x and z, with short ways for
// those that are 0.
void Mat4SetEulerAngles34(f32 a, f32 b, f32 c, EMat4 &out)
{
    f32 sinA, cosA;
    f32 sinB, cosB;
    f32 sinC, cosC;
    if (c == 0.0f) {
        if (b == 0.0f) {
            out.m[2][1] = 0.0f;
            out.m[1][1] = 1.0f;
            out.m[1][2] = 0.0f;
            out.m[1][0] = 0.0f;
            out.m[0][1] = 0.0f;
            if (a != 0.0f) {
                SinCosfInline(a, sinA, cosA);
                out.m[0][0] = out.m[2][2] = cosA;
                out.m[2][0] = sinA;
                out.m[0][2] = -sinA;
            } else {
                out.m[0][0] = out.m[2][2] = 1.0f;
                out.m[0][2] = out.m[2][0] = 0.0f;
            }
        } else {
            SinCosfInline(b, sinB, cosB);
            if (a == 0.0f) {
                out.m[0][0] = 1.0f;
                out.m[0][1] = out.m[0][2] = out.m[1][0] = out.m[2][0] = 0.0f;
                out.m[1][1] = out.m[2][2] = cosB;
                out.m[1][2] = sinB;
                out.m[2][1] = -sinB;
            } else {
                SinCosfInline(a, sinA, cosA);
                out.m[0][0] = cosA;
                out.m[0][1] = 0.0f;
                out.m[0][2] = -sinA;
                out.m[1][1] = cosB;
                out.m[2][1] = -sinB;
                out.m[1][0] = sinB * sinA;
                out.m[1][2] = sinB * cosA;
                out.m[2][0] = cosB * sinA;
                out.m[2][2] = cosB * cosA;
            }
        }
    } else {
        SinCosfInline(c, sinC, cosC);
        if (b == 0.0f) {
            if (a == 0.0f) {
                out.m[2][2] = 1.0f;
                out.m[0][2] = out.m[1][2] = out.m[2][0] = out.m[2][1] = 0.0f;
                out.m[1][1] = out.m[0][0] = cosC;
                out.m[0][1] = sinC;
                out.m[1][0] = -sinC;
            } else {
                SinCosfInline(a, sinA, cosA);
                out.m[2][0] = sinA;
                out.m[2][1] = 0.0f;
                out.m[2][2] = cosA;
                out.m[0][1] = sinC;
                out.m[1][1] = cosC;
                out.m[0][0] = cosC * cosA;
                out.m[0][2] = -(cosC * sinA);
                out.m[1][0] = -(sinC * cosA);
                out.m[1][2] = sinC * sinA;
            }
        } else {
            SinCosfInline(b, sinB, cosB);
            if (a == 0.0f) {
                out.m[2][0] = 0.0f;
                out.m[2][1] = -sinB;
                out.m[2][2] = cosB;
                out.m[0][0] = cosC;
                out.m[1][0] = -sinC;
                out.m[0][1] = sinC * cosB;
                out.m[0][2] = sinC * sinB;
                out.m[1][1] = cosC * cosB;
                out.m[1][2] = cosC * sinB;
            } else {
                SinCosfInline(a, sinA, cosA);
                out.m[2][1] = -sinB;
                f32 sinCsinB = sinC * sinB;
                out.m[0][0] = cosC * cosA + sinCsinB * sinA;
                out.m[0][1] = sinC * cosB;
                out.m[0][2] = sinCsinB * cosA - cosC * sinA;
                f32 cosCsinB = sinB * cosC;
                out.m[1][0] = cosCsinB * sinA - sinC * cosA;
                out.m[1][1] = cosC * cosB;
                out.m[1][2] = sinC * sinA + cosCsinB * cosA;
                out.m[2][0] = cosB * sinA;
                out.m[2][2] = cosB * cosA;
            }
        }
    }
    out.m[0][3] = out.m[1][3] = out.m[2][3] = 0.0f;
}

// The next number: the sum of two of the last twenty.
static inline u32 NextRand2()
{
    int index = gRandIndexk2 - 1;
    int other = index + 3;
    if (index < 0)
        index = 19;
    else if (other > 19)
        other -= 20;
    u32 value = gRandTable2[index] + gRandTable2[other];
    gRandTable2[index] = value;
    gRandIndexk2 = index;
    return value;
}

void PreComputeRand32Table()
{
    for (int i = 0; i < 128; i++)
        gPrecomputedRand32Table[i] = NextRand2();
    gPrecomputedTableIndex = 0;
}

// Park and Miller's generator, 16807 * seed modulo 2^31 - 1, without a division.
void SetSeed2(int seed)
{
    gRandIndexk2 = 20;
    gRand = seed;
    for (int i = 0; i < 20; i++) {
        u32 high = ((u32)gRand >> 16) * 16807;
        u32 low = ((u32)gRand & 0xFFFF) * 16807;
        gRand = low + ((high & 0x7FFF) << 16) + (high >> 15);
        if (gRand < 0)
            gRand += 0x80000001;
        gRandTable2[i] = gRand;
    }
}

void InitEffectsMath()
{
}

void InitUnusedNumbers()
{
    gUnusedNumber1 = 0x49;
    gUnusedNumber2 = 0x125;
}

} // namespace Effects
