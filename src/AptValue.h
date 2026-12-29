#ifndef APTVALUE_H
#define APTVALUE_H

#pragma interface

#include "AptNativeString.h"
#include "common/types.h"
#include "EAStringC.h"

extern "C" void *memmove(void *to, const void *from, unsigned int size); // 0x47C384

class AptArray;
class AptCIH;
class AptDate;
class AptInteger;
class AptObject;
class AptFloat;
class AptNativeHash;
class AptString;
class AptScriptFunctionBase;
class AptXmlNode;
class AptRegister;
class AptPrototype;
class AptLookup;
class AptXml;
class AptXmlAttributes;
class AptValue;

// Wii: AptValueVector, the values whose last Release waits for the end of the frame.
class AptValueVector {
public:
    int mCapacity;      // 0x0
    int mCount;         // 0x4
    AptValue **mValues; // 0x8

    AptValueVector(int capacity); // 0x3B3528
    ~AptValueVector();            // 0x3B3570

    int IsVectorFull() const { return !(mCount < mCapacity); }
    int GetNumValues() const { return mCount; }
    void ReleaseValues(); // 0x3B35D8
    // Closes the gap a value leaves, without releasing it.
    void RemoveAt(int index)
    {
        mCount--;
        if (mCount != 0 && index != mCount)
            memmove(&mValues[index], &mValues[index + 1], (mCount - index) * sizeof(AptValue *));
        mValues[mCount] = 0;
    }
    AptValue *GetAt(int index) { return mValues[index]; }
    AptValue *PopValue() { return mValues[--mCount]; }
    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size);
    void PushValue(AptValue *value); // 0x3ACF28, inlined in most places (_Apt.h)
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
    unsigned int mGCMark : 1;               // bit 1, Wii setGCMark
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
    int isScriptFunction() const;
    int isNativeFunction() const;
    AptScriptFunctionBase *c_scriptfunction() const { return (AptScriptFunctionBase *)this; }
    int isFloat() const;  // Wii, inlined on PS2
    int isExtern() const; // Wii, inlined on PS2
    int isArray() const;  // Wii, inlined on PS2
    int isXmlNode() const;
    int isXml() const;
    int isXmlAttributes() const;
    AptXmlNode *c_xmlnode() const;
    AptXml *c_xml() const;
    AptXmlAttributes *c_xmlattributes() const;
    int isObject() const; // Wii, inlined on PS2
    int isPrototype() const;
    int isBoolean() const;  // Wii, inlined on PS2 (AptActionOpcodes.cpp, with the next three)
    int isRegister() const;
    int isLookup() const;
    int isNone() const;
    AptRegister *c_register() const { return (AptRegister *)this; }
    AptLookup *c_lookup() const { return (AptLookup *)this; }
    int isKey() const;        // Wii, inlined on PS2 (AptKeyMembers.cpp)
    int isTextFormat() const; // Wii, inlined on PS2 (AptCharacter.cpp)
    int isSound() const;  // Wii, inlined on PS2 (AptSound.cpp)
    // Wii: the value as an integer, unchecked.
    AptObject *c_object() const { return (AptObject *)this; }
    AptPrototype *c_prototype() const { return (AptPrototype *)this; }
    AptFloat *c_float() const { return (AptFloat *)this; }
    AptInteger *c_integer() const { return (AptInteger *)this; }
    AptString *c_string() const;
    AptDate *c_date() const; // unchecked (AptDate.h)
    // The setters below have bodies in _Apt.h too: the constructors, compiled with the class
    // headers, call the out-of-line copies, and later code inlines them.
    void setVtblIndex(AptVirtualFunctionTable_Indices type); // 0x3ACD88
    void setRefCount(unsigned int count);                    // 0x3ACD38
    void setIsDefined(bool defined);                         // 0x3ACDA8
    bool getGCMark() const
    {
        bool mark = mGCMark;
        return mark;
    }
    unsigned int getGCRoot() const { return mGCRoot; }
    void setGCMark(bool mark);                               // 0x3ACDC8
    void setGCRoot(unsigned int root);                       // 0x3ACDE8
    void incGCRoot(); // Wii's names, both inlined on PS2
    void decGCRoot();
    void SetMaxRefCountHit(bool hit);                        // 0x3ACD00
    void SetReleaseAtEnd();                                  // 0x3ACE18
    void ClearReleaseAtEnd();                                // 0x3ACE28
    unsigned int getRefCount() const { return mRefCount; }
    bool GetMaxRefCountHit() { return mMaxRefCountHit; }
    void SetAllowDelayedDeletion(bool allow) { mAllowDelayedDeletion = allow; }
    bool GetAllowDelayedDeletion() { return mAllowDelayedDeletion; }
    bool IsReleaseAtEnd() { return mReleaseAtEnd; }

    // Wii: AptValue::CIH_ONLY, the tag of the constructor character instances use: they are
    // not released at the end of the frame, nor is their deletion ever delayed.
    enum CIH_ONLY { kCIHOnly };

    AptValue(AptVirtualFunctionTable_Indices type);           // 0x3ACB48
    AptValue(AptVirtualFunctionTable_Indices type, CIH_ONLY); // 0x3ACC28

    // Wii c_array: the value as an array, unchecked.
    EAStringC urlEncode(); // 0x3AB7B8: the members as name=value pairs
    EAStringC urlEncodeCustomRender(); // 0x3ABA60: only the members with an underscore
    AptArray *c_array() const { return (AptArray *)this; }

    void toString(char *out) const;      // 0x3A8A48
    void toString(EAStringC &out) const; // 0x3A8AC8
    int toInteger() const;               // 0x3A8700
    float toFloat() const;               // 0x3A8808
    bool toBool() const;                 // 0x3A88E8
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
    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const;
    virtual int objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value);
    virtual void DeleteThis();
    virtual void PreDestroy();
    virtual void DestroyGCPointers();
    virtual bool IsGarbageCollected() const = 0;
    virtual void RegisterReferences() const = 0;
    virtual ~AptValue();

    // While set, Release keeps garbage-collected values whose count reaches 0 (Wii lbz, PS2 lw).
    static bool sbSuspendRefcountDeletions; // 0x49F5A8
    static int snCurrentAllocationNumber; // 0x49F5B0
    // Called by RegisterReferences for each pointer a value holds.
    static void (*sReferenceRegistrationCb)(const AptValue *owner, AptValue *value, const char *name); // 0x49F5AC
};

// Debug tracing: AddRef and Release print values of this type, or this one object.
extern int gVftTrackThisType;            // 0x49F5C0
extern AptValue *gpTrackThisObject;      // 0x49F5C4
extern AptValueVector *gpValuesToRelease; // 0x49DF74
// The script's undefined, an AptNone.
extern AptValue *gpUndefinedValue;       // 0x52ABEC
extern AptValue *gpExternValue;          // 0x52AC00
// Wii: the prototype of objects made by scripts.
extern AptValue *gpGlobalObjectPrototype;    // 0x52ABF0
// Wii: the prototype of movie clips.
extern AptValue *gpGlobalMovieclipPrototype; // 0x52ABF4
extern AptValue *gpObjectPrototype;      // 0x49F5B4
extern AptValue *gpObjRegistrationFunc;  // 0x52AC08

#endif
