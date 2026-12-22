#ifndef APTSTRINGVECTOR_H
#define APTSTRINGVECTOR_H

#include "common/types.h"

// Wii: EA::String::BasicString<StringAsVectorEncoding<T>, StringAsVectorPolicy>, EA's string
// used as a vector: up to two elements live in the object, more in an array of their own. Only
// the destructor has been read, so the first two names are guesses from the string class.
template <class T> class AptStringVector {
public:
    int mLength;   // 0x0
    int mCapacity; // 0x4
    T *mData;      // 0x8: mLocal until it grows
    T mLocal[2];   // 0xC

    ~AptStringVector()
    {
        if (mData != mLocal)
            Reallocate(mData, 0);
    }

private:
    static void Reallocate(T *data, int count)
    {
        if (!data)
            new T[count];
        else if (count == 0)
            delete[] data;
    }
};

#endif
