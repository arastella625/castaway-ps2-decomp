#ifndef BASE_CORE_EBITARRAY_H
#define BASE_CORE_EBITARRAY_H

#pragma interface

#include "common/types.h"

// Wii: EBitArray, a resizable array of bits. PS2 vtable 0x4FE7C8.
class EBitArray {
public:
    u32 *mData;    // 0x00
    int mSize;     // 0x04  in bits
    int mCapacity; // 0x08  in bits, a multiple of 32
    u32 mGrowBy;   // 0x0c  in bits, a multiple of 32
    // vptr 0x10

    EBitArray();

    virtual ~EBitArray();
    virtual void *AllocateMemory(unsigned long size);
    virtual void FreeMemory(void *memory);

    void Deallocate();
    void SetBit(u32 index, bool value); // our name; the Wii inlines it
    // Our name; PS2 inlines it in every decompressor. A bit past the end reads as 0.
    bool GetBit(u32 index) const
    {
        if (index >= (u32)mSize)
            return false;
        u32 mask = 1 << (index % 32);
        return (mData[index / 32] & mask) != 0;
    }
    // A whole word's mask comes out 0 (the EE shifts by the low five bits), hence the test.
    u32 GetBitsInWord(u32 word, u32 shift, int count) const
    {
        u32 mask = (1 << count) - 1;
        if (mask)
            return (mData[word] >> shift) & mask;
        return mData[word];
    }
    // Our names, inlined the same way: `count` bits from `start` on, across two words at most.
    u32 GetBits(int start, int count) const
    {
        if (count) {
            u32 shift = start & 31;
            u32 lastWord = (u32)(start + count - 1) >> 5;
            u32 word = start >> 5;
            if (word == lastWord)
                return GetBitsInWord(word, shift, count);
            u32 mask = (1 << ((start + count) & 31)) - 1;
            return ((mData[lastWord] & mask) << (32 - shift)) | (mData[word] >> shift);
        }
        return 0;
    }
    // Thirty-two bits that are a float already. Name ours.
    f32 GetFloat(int start) const
    {
        union {
            u32 bits;
            f32 value;
        } raw;
        raw.bits = GetBits(start, 32);
        return raw.value;
    }
    // The top one of `count` bits is the sign. Name ours.
    int GetSignedBits(int start, int count) const
    {
        if (!count)
            return 0;
        int last = count - 1;
        if (GetBit(start + last))
            return (-1 << last) | GetBits(start, last);
        return GetBits(start, last);
    }
    void SetGrowBy(int bits);
    // Resizes to `size` bits with room for `capacity`, or for `size` when that is 0. New bits are 0.
    void SetSize(int size, int capacity);
    int GetElementCount() const; // in words
};

#endif
