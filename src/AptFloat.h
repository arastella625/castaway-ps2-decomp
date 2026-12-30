#ifndef APTFLOAT_H
#define APTFLOAT_H

#include "AptValueNoGC.h"

// Wii: AptFloat, a Flash number that is not an integer. PS2 vtable 0x4F8B98, stored by the
// inlined constructor (_FunctionAptActionIncrement); 16 bytes from the non-GC pool, recycled
// through a free list like AptInteger's.
class AptFloat : public AptValueNoGC {
public:
    union {
        float mValue;          // 0xC
        AptFloat *mNextFree;   // 0xC, while on the free list
    };

    AptFloat(float value) : AptValueNoGC((AptVirtualFunctionTable_Indices)6) { mValue = value; }
    virtual ~AptFloat();

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }

    // Out of line on Wii; inlined on PS2.
    static AptFloat *Create(float value)
    {
        AptFloat *number = spFirstFree;
        if (number) {
            spFirstFree = number->mNextFree;
            number->SetReleaseAtEnd();
            gpValuesToRelease->PushValue(number);
            number->mValue = value;
            return number;
        }
        return new AptFloat(value);
    }

    static AptFloat *spFirstFree; // 0x49F620
};

#endif
