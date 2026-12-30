#ifndef APTVALUESET_H
#define APTVALUESET_H

#include "AptValue.h"
#include "AptValueGCAllocator.h"

extern "C" void *memset(void *to, int value, unsigned int size); // 0x47C480

#define APTVALUESET_H_FILE APT_SOURCE_DIR "_AptSet.h"

// Wii: AptValueSet<T> (_AptSet.h), a small open hash of counted pointers (the Key listeners). All inlined
// on PS2. A new entry starts looking for a free slot at the count, not at a hash.
template <class T> class AptValueSet {
public:
    unsigned short mCount;    // 0x0
    unsigned short mCapacity; // 0x2
    T *mValues;               // 0x4

    AptValueSet(int capacity)
    {
        mCapacity = capacity;
        mValues = (T *)gpNonGCPoolManager->Allocate(mCapacity * sizeof(T));
        mCount = 0;
        memset(mValues, 0, mCapacity * sizeof(T));
    }
    ~AptValueSet()
    {
        int left = mCount;
        for (int i = 0; i < mCapacity; i++) {
            if (mValues[i]) {
                mValues[i]->Release(__PRETTY_FUNCTION__, APTVALUESET_H_FILE, 0x19);
                if (--left == 0)
                    break;
            }
        }
        gpNonGCPoolManager->Deallocate(mValues, mCapacity * sizeof(T));
    }
    int capacity() { return mCapacity; }
    int has(T value)
    {
        for (int i = 0; i < mCapacity; i++) {
            if (mValues[i] == value)
                return 1;
        }
        return 0;
    }
    void add(T value)
    {
        // Two statements: int i = ++mCount swaps the registers of the count and the values.
        mCount++;
        int i = mCount;
        while (mValues[i]) {
            if (i >= mCapacity)
                i = 0;
            i++;
        }
        mValues[i] = value;
        value->AddRef(__PRETTY_FUNCTION__, APTVALUESET_H_FILE, 0x38);
    }
    int remove(T value)
    {
        if (mCount == 0)
            return 0;
        int i = 0;
        while (i < mCapacity && mValues[i] != value)
            i++;
        if (i < mCapacity) {
            mCount--;
            mValues[i]->Release(__PRETTY_FUNCTION__, APTVALUESET_H_FILE, 0x4d);
            mValues[i] = 0;
            return 1;
        }
        return 0;
    }
};

#endif
