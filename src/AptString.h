#ifndef APTSTRING_H
#define APTSTRING_H

#pragma interface

#include "AptValueNoGC.h"
#include "AptObject.h"
#include "StringPool.h"

// Wii: AptString, a string value (type 1) holding an EAStringC. Not garbage-collected: its
// constructor (0x3A4BC0) chains to AptValueNoGC's, it comes from the non-GC pool, and its
// vtable (0x4EF230) has AptValueNoGC's IsGarbageCollected and RegisterReferences. 20 bytes.
class AptString : public AptValueNoGC {
public:
    static void CleanNativeFunctions(); // 0x3A4DA0
    EAStringC mString;     // 0xC
    AptString *mNextFree;  // 0x10: the next on StringPool's free list; 0 from the constructor

    AptString();                 // 0x3A4BC0
    AptString(const char *text); // 0x3A4CA8

    virtual void ForceDelete(); // 0x3A4D50
    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const; // 0x3A6BA0
    virtual void DeleteThis();  // 0x3A4D00
    virtual ~AptString();       // 0x3A4C18

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }
    static void operator delete(void *block, unsigned int size) { gpNonGCPoolManager->Deallocate(block, size); }

    // Deleting a string puts it on StringPool's free list, keeping a buffer of up to 0x20
    // characters.
    void Destroy()
    {
        mNextFree = StringPool::spFirstFree;
        StringPool::spFirstFree = this;
        if (mString.IsEnoughSize(0x21))
            mString.Clear();
    }

    EAStringC *GetInternalString() { return &mString; }

    // Out of line on Wii; inlined on PS2, where the game compiled them before EAStringC's
    // inline bodies, so their string operations call the out-of-line copies (see
    // AptActionInterpreter.cpp). A recycled string is emptied, as a new one is.
    static AptString *Create()
    {
        AptString *string = StringPool::spFirstFree;
        if (string) {
            StringPool::spFirstFree = string->mNextFree;
            string->SetReleaseAtEnd();
            gpValuesToRelease->PushValue(string);
            if (!string->mString.IsEmpty())
                string->mString.ReserveSize(0);
            return string;
        }
        return new AptString;
    }
    static AptString *Create(const char *text); // 0x3A7668
    void cpy(const char *text) { mString = text; }
    void cpy(const EAStringC *text) { mString = *text; }

    // The script methods. With no arguments slice, substr, substring and indexOf return
    // undefined; lastIndexOf always does.

    // The methods' objects, made as scripts ask for them.
    static AptValue *psMethod_charAt; // 0x49F300
    static AptValue *psMethod_charCodeAt; // 0x49F304
    static AptValue *psMethod_concat; // 0x49F308
    static AptValue *psMethod_fromCharCode; // 0x49F30C
    static AptValue *psMethod_indexOf; // 0x49F310
    static AptValue *psMethod_lastIndexOf; // 0x49F314
    static AptValue *psMethod_slice; // 0x49F318
    static AptValue *psMethod_split; // 0x49F31C
    static AptValue *psMethod_substr; // 0x49F320
    static AptValue *psMethod_substring; // 0x49F324
    static AptValue *psMethod_toLowerCase; // 0x49F328
    static AptValue *psMethod_toUpperCase; // 0x49F32C

    static AptValue *sMethod_charAt(AptValue *self, int count);       // 0x3A5060
    static AptValue *sMethod_charCodeAt(AptValue *self, int count);   // 0x3A51E8
    static AptValue *sMethod_concat(AptValue *self, int count);       // 0x3A5400
    static AptValue *sMethod_fromCharCode(AptValue *self, int count); // 0x3A5638
    static AptValue *sMethod_indexOf(AptValue *self, int count);      // 0x3A5828
    static AptValue *sMethod_lastIndexOf(AptValue *self, int count);  // 0x3A5A68
    static AptValue *sMethod_slice(AptValue *self, int count);        // 0x3A5A78
    static AptValue *sMethod_split(AptValue *self, int count);        // 0x3A5D98
    static AptValue *sMethod_substr(AptValue *self, int count);       // 0x3A63E0
    static AptValue *sMethod_substring(AptValue *self, int count);    // 0x3A6648
    static AptValue *sMethod_toLowerCase(AptValue *self, int count);  // 0x3A68D0
    static AptValue *sMethod_toUpperCase(AptValue *self, int count);  // 0x3A6A38
};

// Wii: AptStringObject (type 0x2A), a String object wrapping a string value. PS2 vtable
// 0x4DF6A0, stored by the destructor (0x37B2C0). Its functions are in _Apt.h on Wii.
class AptStringObject : public AptObject {
public:
    AptString *mString; // 0x24

    // Out of line on Wii; inlined on PS2 (_createObject).
    AptStringObject(AptString *string) : AptObject((AptVirtualFunctionTable_Indices)0x2a, 8)
    {
        setString(string);
    }

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const; // 0x37B3C8
    virtual ~AptStringObject(); // 0x37B2C0

    // Takes a reference on the string; the old one is not released.
    void setString(AptString *string); // 0x37B370
};

// Wii: the string itself, or the one a String object wraps; no type test beyond that.
inline AptString *AptValue::c_string() const
{
    if (getVtblIndex() == 1)
        return (AptString *)this;
    return ((AptStringObject *)this)->mString;
}

#endif
