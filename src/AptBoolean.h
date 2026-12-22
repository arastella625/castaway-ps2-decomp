#ifndef APTBOOLEAN_H
#define APTBOOLEAN_H

#pragma interface

#include "AptValueNoGC.h"

// Wii: AptBoolean (type 5), a true or false value. PS2 vtable 0x4F81C0; 16 bytes. Recycled
// through a free list like AptInteger.
class AptBoolean : public AptValueNoGC {
public:
    union {
        int mValue;            // 0xC
        AptBoolean *mNextFree; // 0xC, while on the free list
    };

    AptBoolean(bool value) : AptValueNoGC((AptVirtualFunctionTable_Indices)5) { mValue = value; }
    virtual ~AptBoolean();

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }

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
