#ifndef ENGINE_RESOURCE_TRPTR_H
#define ENGINE_RESOURCE_TRPTR_H

#include "game/level/EResource.h"

// Wii: TRPtr, a counted reference to a resource. The Wii keeps Release, Ptr, operator bool and
// the assignment as functions of their own; PS2 inlines them.
template <class T> class TRPtr {
public:
    T *mPtr; // 0x0

    TRPtr() : mPtr(0) {}
    ~TRPtr() { Release(); }
    void Release()
    {
        if (mPtr) {
            ((EResource *)mPtr)->DelRef();
            mPtr = 0;
        }
    }
    TRPtr &operator=(T *ptr)
    {
        Release();
        mPtr = ptr;
        return *this;
    }
    T *Ptr() const { return mPtr; }
    T *operator->() const { return mPtr; }
    operator T *() const { return mPtr; }
};

#endif
