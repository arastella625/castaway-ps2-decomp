#ifndef APTBOOLEAN_H
#define APTBOOLEAN_H

#pragma interface

#include "AptValueNoGC.h"

// Wii: AptBoolean (type 5), a true or false value. PS2 vtable 0x4F81C0; 16 bytes. Recycled
// through a free list like AptInteger.
class AptBoolean : public AptValueNoGC {
public:
    union {
        bool mValue;           // 0xC: a bool is a word on PS2
        AptBoolean *mNextFree; // 0xC, while on the free list
    };

    AptBoolean(bool value) : AptValueNoGC((AptVirtualFunctionTable_Indices)5) { mValue = value; }
    virtual void ForceDelete(); // 0x3B31C0
    virtual void DeleteThis();  // 0x3B31A8
    virtual ~AptBoolean(); // 0x3B31D8

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size); // 0x3B3230

    // Deleting a value puts it on the free list; only ClearPool gives the memory back.
    void Destroy()
    {
        mNextFree = spFirstFree;
        spFirstFree = this;
    }
    static void ClearPool(); // 0x3B3120

    // Out of line on Wii; inlined on PS2.
    static AptBoolean *Create(bool value)
    {
        AptBoolean *boolean = spFirstFree;
        if (boolean) {
            spFirstFree = boolean->mNextFree;
            boolean->SetReleaseAtEnd();
            gpValuesToRelease->PushValue(boolean);
            boolean->mValue = value;
            return boolean;
        }
        return new AptBoolean(value);
    }

    static AptBoolean *spFirstFree; // 0x49F61C
};

#endif
