#include "common/ReconBuffer.h"

// Wii: Precision. A signed value of mBits bits; mMask has the bits from its sign bit up.
struct Precision {
    int mBits; // 0x0
    int mMask; // 0x4

    int GetBitCount() { return mBits; }
    // The bits from the sign bit up are all set or all clear.
    bool Fits(int value)
    {
        int high = value & mMask;
        return high == mMask || high == 0;
    }
    void SignExtend(int *value)
    {
        if (*value & mMask)
            *value |= mMask;
    }
};

// Wii: Scheme, the four sizes a value can be packed in.
struct Scheme {
    Precision mPrecisions[4];

    int GetSize(int value)
    {
        if (mPrecisions[0].Fits(value))
            return 0;
        if (mPrecisions[1].Fits(value))
            return 1;
        if (mPrecisions[2].Fits(value))
            return 2;
        if (mPrecisions[3].Fits(value))
            return 3;
        return 4;
    }
    Precision *GetPrecision(int size) { return &mPrecisions[size]; }
};

// A bit that says whether the value is anything but 0, two bits for its size, then the value.
void ReconBuffer::ReconCmprInt(int *value, Scheme *scheme)
{
    if (field_0xc == kWrite || field_0xc == kCount) {
        int nonZero = *value != 0;
        ReconBits(1, &nonZero);
        if (nonZero) {
            int size = scheme->GetSize(*value);
            ReconBits(2, &size);
            ReconBits(scheme->GetPrecision(size)->GetBitCount(), value);
        }
    } else {
        int nonZero;
        ReconBits(1, &nonZero);
        if (nonZero) {
            int size;
            ReconBits(2, &size);
            Precision *precision = scheme->GetPrecision(size);
            ReconBits(precision->GetBitCount(), value);
            precision->SignExtend(value);
        } else {
            *value = 0;
        }
    }
}
