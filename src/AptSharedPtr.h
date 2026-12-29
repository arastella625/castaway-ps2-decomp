#ifndef APTSHAREDPTR_H
#define APTSHAREDPTR_H

#include "common/types.h"

void *AptNonGCAllocSaveSize(unsigned int size); // 0x363998
void AptNonGCFreeSavedSize(void *block);        // 0x3639D0

class AptFile;

// Wii: the counting behind AptSharedPtr<AptFile>, out of line in both builds. Each returns
// the new count (PS2 lw, addiu, sw with the count left in v0).
int AptSharedPtrIncRef(AptFile *file);  // 0x399D88
int AptSharedPtrDecRef(AptFile *file);  // 0x399D98
void AptSharedPtrDelete(AptFile *file); // 0x399DA8

class AptLinkerThingy;
int AptSharedPtrIncRef(AptLinkerThingy *thingy);  // 0x399E28
int AptSharedPtrDecRef(AptLinkerThingy *thingy);  // 0x399E38
void AptSharedPtrDelete(AptLinkerThingy *thingy); // 0x399E48

// Wii: AptSharedPtr<T>, a counted pointer; its members are out of line on Wii (in the game's
// unity.cpp) and inlined on PS2 (AptCompleteAnimationAsyncLoad).
template <class T> class AptSharedPtr {
public:
    T *mPtr; // 0x0

    static void *operator new[](unsigned int size) { return AptNonGCAllocSaveSize(size); }
    static void operator delete[](void *block) { AptNonGCFreeSavedSize(block); }

    AptSharedPtr() : mPtr(0) {}
    AptSharedPtr(T *file) : mPtr(file)
    {
        if (mPtr)
            AptSharedPtrIncRef(mPtr);
    }
    AptSharedPtr(const AptSharedPtr &other) : mPtr(other.mPtr)
    {
        if (mPtr)
            AptSharedPtrIncRef(mPtr);
    }
    ~AptSharedPtr() { Dispose(); }
    AptSharedPtr &operator=(const AptSharedPtr &other)
    {
        if (&other != this) {
            Dispose();
            mPtr = other.mPtr;
            if (mPtr)
                AptSharedPtrIncRef(mPtr);
        }
        return *this;
    }
    T *Get() const { return mPtr; }
    bool operator!() const { return mPtr == 0; }
    operator bool() const { return mPtr != 0; }
    T *operator->() const { return mPtr; }
    void Dispose()
    {
        if (mPtr) {
            if (AptSharedPtrDecRef(mPtr) == 0)
                AptSharedPtrDelete(mPtr);
        }
    }
};

template <class T> inline bool operator==(const AptSharedPtr<T> &a, int b)
{
    return a.Get() == (T *)b;
}

template <class T> inline bool operator!=(const AptSharedPtr<T> &a, int b)
{
    return a.Get() != (T *)b;
}

template <class T, class U> inline bool operator==(const AptSharedPtr<T> &a, const AptSharedPtr<U> &b)
{
    return a.Get() == b.Get();
}

#endif
