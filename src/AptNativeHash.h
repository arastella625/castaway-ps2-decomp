#ifndef APTNATIVEHASH_H
#define APTNATIVEHASH_H

#include "common/types.h"

class AptValue;
class EAStringC;

// Wii: AptNativeHash (AptNativeHash.cpp), an object's named members. 20 bytes: the Wii
// constructor stores five words. Lookup answers "__proto__" from +0x8 and "prototype" from
// +0xC before searching the table.
class AptNativeHash {
public:
    int mTableSize;       // 0x0: a power of two
    void *mTable;         // 0x4
    AptValue *mProto;     // 0x8: Wii Get__Proto__
    AptValue *mPrototype; // 0xC: Wii GetPrototype
    int mEventHandlers;   // 0x10: a mask of the clip events with handlers

    ~AptNativeHash();                                       // 0x3A2478
    void DestroyGCPointers();                               // 0x3A2580
    void Set(const EAStringC *name, AptValue *value);       // 0x3A26B0
    AptValue *Lookup(const EAStringC *name) const;          // 0x3A2AB8
    void RegisterReferences(const AptValue *owner) const;   // 0x3A35A8

    AptValue *Get__Proto__() const { return mProto; }
    AptValue *GetPrototype() const { return mPrototype; }
    // Out of line on Wii (in AptScriptFunction.cpp); 0x3B0458, which the names list calls
    // GetHashSize, is a different function.
    int GetHashSize() { return mTableSize; }
    void SetEventHandler(int events) { mEventHandlers |= events; }
    void RemoveEventHandler(int events) { mEventHandlers &= ~events; }
    int HasEventHandler(int events) const { return mEventHandlers & events; }
};

#endif
