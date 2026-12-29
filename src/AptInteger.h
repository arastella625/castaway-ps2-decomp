#ifndef APTINTEGER_H
#define APTINTEGER_H

#pragma interface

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
    virtual void ForceDelete(); // 0x3B3470
    virtual void DeleteThis();  // 0x3B3458
    virtual ~AptInteger(); // 0x3B3488

    int GetInt() const { return mValue; }

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size); // 0x3B34E0

    // Deleting a value puts it on the free list; only ClearPool gives the memory back.
    void Destroy()
    {
        mNextFree = spFirstFree;
        spFirstFree = this;
    }
    static void ClearPool(); // 0x3B33D0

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

// Wii: AptRegister and AptLookup, a push action's operands that name a register or a constant
// of the dictionary. Only the field stackPushIndirect reads is placed.
class AptRegister : public AptValueNoGC {
public:
    int mIndex; // 0xC

    AptRegister(int index) : AptValueNoGC((AptVirtualFunctionTable_Indices)4) { mIndex = index; }
    virtual ~AptRegister(); // 0x37B200
};
class AptLookup : public AptValueNoGC {
public:
    int mIndex; // 0xC

    AptLookup(int index) : AptValueNoGC((AptVirtualFunctionTable_Indices)5) { mIndex = index; }
    virtual ~AptLookup(); // 0x37B260
};

#endif
