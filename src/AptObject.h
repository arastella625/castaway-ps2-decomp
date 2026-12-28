#ifndef APTOBJECT_H
#define APTOBJECT_H

#pragma interface

#include "AptValueWithHash.h"

class AptArray;

// Wii: AptObject (AptObject.cpp), a script object. PS2 vtable 0x4F4438, stored by the
// destructor (0x3AE0D8) and by AptArray's implicit one; 36 bytes. The word at +0x20 holds the
// number of interfaces it implements in its low byte (SetImplementedObjects stores a byte),
// the has-class flag at bit 8 and the Wii's getInMainInst flag at bit 9.
class AptObject : public AptValueWithHash {
public:
    unsigned int mNumImplementedObjects : 8; // 0x20, bits 0-7
    unsigned int mHasClass : 1;              // bit 8
    unsigned int mInMainInst : 1;            // bit 9
    unsigned int mObjectFlags : 22;          // bits 10-31, not read yet

    // Out of line on Wii; inlined on PS2 (AptArray's constructor).
    AptObject(AptVirtualFunctionTable_Indices type, int size) : AptValueWithHash(type, size)
    {
        mNumImplementedObjects = 0;
        mHasClass = 0;
        mInMainInst = 0;
    }

    // Out of line on Wii; inlined on PS2 (_FunctionAptActionInitObject).
    void Set(const EAStringC *name, AptValue *value) { mHash.Set(name, value); }
    AptValue *Lookup(const EAStringC *name) const { return mHash.Lookup(name); }

    virtual int getHasClass() const;
    virtual void setHasClass(int hasClass);
    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const;
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    virtual ~AptObject();

    int getInMainInst() const { return mInMainInst; }
    void setInMainInst(int inMainInst) { mInMainInst = inMainInst ? 1 : 0; }
    void SetImplementedObjects(AptArray *interfaces, int count);
    AptArray *GetImplementedObjects(int *count) const;
    int DoesImplementObject(AptValue *object) const;
};

// Inline in the original: the subclasses' destructors have this body. AptObject.cpp writes it
// out of line instead, for the game's own copy (0x3AE0D8).
#ifndef APTOBJECT_DEFINES_DESTRUCTOR
inline AptObject::~AptObject() {}
#endif

// Wii: AptPrototype, the prototype object of a class, holding its super constructor at +0x20.
// PS2 vtable 0x4F44C0, stored by the destructor (0x3AE010); 36 bytes.
class AptPrototype : public AptValueWithHash {
public:
    AptValue *mSuperConstructor; // 0x20

    // Out of line on Wii; inlined on PS2. The setter comes from _Apt.h.
    AptPrototype() : AptValueWithHash((AptVirtualFunctionTable_Indices)0x1c, 8)
    {
        mSuperConstructor = 0;
        SetAllowDelayedDeletion(false);
    }

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const;
    virtual int objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value);
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    virtual ~AptPrototype();

    // Inline on Wii; the game keeps out-of-line copies and calls them.
    AptValue *GetSuperConstructor() const;
    void SetSuperConstructor(AptValue *value);
};

#ifndef APTOBJECT_DEFINES_DESTRUCTOR
// Inlined outside AptObject.cpp (_FunctionAptActionExtends), which has the out-of-line copy.
inline void AptPrototype::SetSuperConstructor(AptValue *value)
{
    AptValue *old = mSuperConstructor;
    mSuperConstructor = value;
    if (value)
        value->AddRef(__PRETTY_FUNCTION__, APT_SOURCE_DIR "AptObject/AptObject.h", 0xda);
    if (old)
        old->Release(__PRETTY_FUNCTION__, APT_SOURCE_DIR "AptObject/AptObject.h", 0xdb);
}
#endif

#endif
