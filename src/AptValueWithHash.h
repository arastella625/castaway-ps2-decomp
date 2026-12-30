#ifndef APTVALUEWITHHASH_H
#define APTVALUEWITHHASH_H

#pragma interface

#include "AptValueGC.h"
#include "AptNativeHash.h"

// Wii: AptValueWithHash, a garbage-collected value with named members. 32 bytes. Its
// destructor (0x3AC8F8) is implicit: it stores no vtable, so it is not written here.
class AptValueWithHash : public AptValueGC {
public:
    AptNativeHash mHash; // 0xC

    // Out of line on Wii; inlined on PS2.
    AptValueWithHash(AptVirtualFunctionTable_Indices type, int size) : AptValueGC(type), mHash(size) {}

    virtual AptNativeHash *GetNativeHashVirtual();
    virtual int ContainsNativeHashVirtual() const;
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
};

#endif
