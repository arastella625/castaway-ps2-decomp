#ifndef APTINTEGER_H
#define APTINTEGER_H

#include "AptValueNoGC.h"

// Wii: AptInteger, a Flash integer. PS2 vtable 0x4F9570, stored by the inlined constructor
// (_FunctionAptActionToInteger); 16 bytes from the non-GC pool. Freed values wait on a list
// threaded through the value word, and Create takes from it first.
class AptInteger : public AptValueNoGC {
public:
    union {
        int mValue;              // 0xC
        AptInteger *mNextFree;   // 0xC, while on the free list
    };

    AptInteger(int value) : AptValueNoGC((AptVirtualFunctionTable_Indices)7) { mValue = value; }
    virtual ~AptInteger();

    int GetInt() const { return mValue; }

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }

    // Out of line on Wii; inlined on PS2. A recycled value goes back on the release list, as
    // a new one would be released at the end of the frame.
    static AptInteger *Create(int value)
    {
        AptInteger *integer = spFirstFree;
        if (integer) {
            spFirstFree = integer->mNextFree;
            integer->SetReleaseAtEnd();
            gpValuesToRelease->PushValue(integer);
            integer->mValue = value;
            return integer;
        }
        return new AptInteger(value);
    }

    static AptInteger *spFirstFree; // 0x49F624
};

#endif
