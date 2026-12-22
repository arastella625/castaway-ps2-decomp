#ifndef APTSHAREDPTR_H
#define APTSHAREDPTR_H

class AptFile;

// Wii: the counting behind AptSharedPtr<AptFile>, out of line in both builds. Each returns
// the new count (PS2 lw, addiu, sw with the count left in v0).
int AptSharedPtrIncRef(AptFile *file);  // 0x399D88
int AptSharedPtrDecRef(AptFile *file);  // 0x399D98
void AptSharedPtrDelete(AptFile *file); // 0x399DA8

// Wii: AptSharedPtr<T>, a counted pointer; its members are out of line on Wii (in the game's
// unity.cpp) and inlined on PS2 (AptCompleteAnimationAsyncLoad).
template <class T> class AptSharedPtr {
public:
    T *mPtr; // 0x0

    AptSharedPtr(const AptSharedPtr &other) : mPtr(other.mPtr)
    {
        if (mPtr)
            AptSharedPtrIncRef(mPtr);
    }
    ~AptSharedPtr() { Dispose(); }
    T *operator->() const { return mPtr; }
    void Dispose()
    {
        if (mPtr) {
            if (AptSharedPtrDecRef(mPtr) == 0)
                AptSharedPtrDelete(mPtr);
        }
    }
};

#endif
