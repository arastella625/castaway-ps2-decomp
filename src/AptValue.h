#ifndef APTVALUE_H
#define APTVALUE_H

#pragma interface

#include "common/types.h"
#include "EAStringC.h"

class AptArray;
class AptCIH;
class AptInteger;
class AptNativeHash;
class AptString;
class AptValue;

// Wii: AptValueVector, the values whose last Release waits for the end of the frame.
class AptValueVector {
public:
    int mCapacity;      // 0x0
    int mCount;         // 0x4
    AptValue **mValues; // 0x8

    int IsVectorFull() const { return !(mCount < mCapacity); }
    int GetNumValues() const { return mCount; }
    void ReleaseValues(); // 0x3B35D8
    void PushValue(AptValue *value);
};

// Where Apt's runtime files were on the build machine: the debug arguments of AddRef and
// Release pass __FILE__, and the game keeps these strings.
#define APT_SOURCE_DIR "D:/Sandboxes/cronus/Urbz2/ui_ehagen/src/target/external/apt/source/Apt/"

// Wii: AptVirtualFunctionTable_Indices, the value type stored in AptValue's mVtblIndex.
// Callers cast the number; the enumerators aren't named yet.
enum AptVirtualFunctionTable_Indices {
    AptVirtualFunctionTable_Indices_Unnamed
};

// Wii: AptValue (AptValue.cpp), every Flash value: numbers, strings, objects, movie clips.
// PS2 vtable 0x4F13C8, stored by the destructor (0x3ACCC8). The vptr is at +0x8, after the
// flag word and the allocation number, because g++ 2.95 puts it after the first class's
// fields; on Wii it is at +0. The Wii reads the flag word with big-endian bit numbers, and
// each field sits at the same bit numbers counted from the other end, so the PS2 order below
// is the Wii's PowerPC bit order read as little-endian (AddRef, Release, the constructors).
class AptValue {
public:
    // The one-bit flags are signed: Release tests them with sra, not srl.
    int mFlag0 : 1;                         // bit 0
    int mGCMark : 1;                        // bit 1, Wii setGCMark
    int mReleaseAtEnd : 1;                  // bit 2, Wii IsReleaseAtEnd
    int mFlag3 : 1;                         // bit 3
    // Unsigned, unlike its neighbours: inlined isCIH reads it as sra 4, andi 1, which only an
    // unsigned field gives (AptNativeHash::UpdateObjectMethods).
    unsigned int mIsDefined : 1;            // bit 4, Wii setIsDefined
    int mAllowDelayedDeletion : 1;          // bit 5
    unsigned int mRefCount : 12;            // bits 6-17, saturating at 0xFFF
    unsigned int mGCRoot : 6;               // bits 18-23, Wii setGCRoot
    int mMaxRefCountHit : 1;                // bit 24: the count reached 0xFFF, so never free
    unsigned int mVtblIndex : 7;            // bits 25-31: the AptVirtualFunctionTable_Indices type
    int mAllocationNumber;                  // 0x4, from snCurrentAllocationNumber

    // The Wii's out-of-line accessors, all inlined on PS2.
    // Bodies in _Apt.h, after the class headers: AptCIH's in-class inlines call the
    // out-of-line copies, as in the game.
    unsigned int getVtblIndex() const; // 0x3ACD28
    bool getIsDefined() const;
    int isUndefined() const;           // 0x3ACE70
    // Out of line on Wii, inlined on PS2; bodies in _Apt.h.
    int isCIH(bool evenIfUndefined) const;
    // Wii: the value as a character instance, with no test (an empty function on Wii).
    AptCIH *c_cih(bool evenIfUndefined) const;
    int isString() const;
    int isInteger() const;
    int isFloat() const;  // Wii, inlined on PS2
    int isExtern() const; // Wii, inlined on PS2
    int isArray() const;  // Wii, inlined on PS2
    int isObject() const; // Wii, inlined on PS2
    // Wii: the value as an integer, unchecked.
    AptInteger *c_integer() const { return (AptInteger *)this; }
    AptString *c_string() const;
    void setGCRoot(unsigned int root);
    // The same body inlined (AptDisplayList::clear); setGCRoot is the out-of-line copy.
    void setGCRootInline(unsigned int root) { mGCRoot = root; }
    unsigned int getRefCount() const { return mRefCount; }
    void SetMaxRefCountHit(bool hit) { mMaxRefCountHit = hit; }
    bool GetMaxRefCountHit() { return mMaxRefCountHit; }
    void setRefCount(unsigned int count)
    {
        if (count > 0xfff) {
            SetMaxRefCountHit(true);
            count = 0xfff;
        }
        mRefCount = count;
    }
    bool GetAllowDelayedDeletion() { return mAllowDelayedDeletion; }
    bool IsReleaseAtEnd() { return mReleaseAtEnd; }
    void SetReleaseAtEnd() { mReleaseAtEnd = 1; }
    void ClearReleaseAtEnd() { mReleaseAtEnd = 0; }

    // Wii c_array: the value as an array, unchecked.
    AptArray *c_array() const { return (AptArray *)this; }

    void toString(EAStringC &out) const; // 0x3A8AC8
    int toInteger() const;               // 0x3A8700
    float toFloat() const;               // 0x3A8808
    int isMCInParentChain() const;
    // Wii: the child of this movie clip with that name, searching from start (0: the first).
    AptValue *findChild(const EAStringC *name, AptValue *start); // 0x3ABD48
    int CanCreateScriptObject() const;

    virtual void AddRef(const char *function, const char *file, int line);
    virtual void Release(const char *function, const char *file, int line);
    virtual void ForceDelete();
    virtual AptNativeHash *GetNativeHashVirtual();
    virtual int ContainsNativeHashVirtual() const;
    virtual int getHasClass() const;
    virtual void setHasClass(int hasClass);
    virtual AptValue *objectMemberLookup(AptValue *context, const EAStringC *name) const;
    virtual int objectMemberSet(AptValue *context, const EAStringC *name, AptValue *value);
    virtual void DeleteThis();
    virtual void PreDestroy();
    virtual void DestroyGCPointers();
    virtual bool IsGarbageCollected() const = 0;
    virtual void RegisterReferences() const = 0;
    virtual ~AptValue();

    // While set, Release keeps garbage-collected values whose count reaches 0 (Wii lbz, PS2 lw).
    static bool sbSuspendRefcountDeletions; // 0x49F5A8
    // Called by RegisterReferences for each pointer a value holds.
    static void (*sReferenceRegistrationCb)(const AptValue *owner, AptValue *value, const char *name); // 0x49F5AC
};

inline void AptValueVector::PushValue(AptValue *value)
{
    if (mCount >= mCapacity) {
        value->ClearReleaseAtEnd();
        return;
    }
    mValues[mCount++] = value;
}

// Debug tracing: AddRef and Release print values of this type, or this one object.
extern int gVftTrackThisType;            // 0x49F5C0
extern AptValue *gpTrackThisObject;      // 0x49F5C4
extern AptValueVector *gpValuesToRelease; // 0x49DF74
// The script's undefined, an AptNone.
extern AptValue *gpUndefinedValue;       // 0x52ABEC
extern AptValue *gpObjRegistrationFunc;  // 0x52AC08

#endif
