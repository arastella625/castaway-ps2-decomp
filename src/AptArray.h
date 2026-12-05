#ifndef APTARRAY_H
#define APTARRAY_H

#pragma interface

#include "AptObject.h"

// Wii: AptArray (AptArray.cpp), a script array. 48 bytes: the element pointers live in a
// buffer from the non-GC pool. Its destructor (0x37F150) is implicit: it stores AptObject's
// vtable, from the inlined ~AptObject, so it is not written here.
class AptArray : public AptObject {
public:
    AptValue **mItems; // 0x24
    int mCapacity;     // 0x28: a power of two, at least 8
    int mCount;        // 0x2C

    virtual AptValue *objectMemberLookup(AptValue *context, const EAStringC *name) const;
    virtual int objectMemberSet(AptValue *context, const EAStringC *name, AptValue *value);
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;

    AptValue *GetAt(int index) const { return mItems[index]; }

    void _reserve(int count);
    void set(int index, AptValue *value);
    AptValue *get(int index) const;
    void toString(EAStringC *out, const EAStringC *separator) const;
};

#endif
