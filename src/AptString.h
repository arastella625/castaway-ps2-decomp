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

    AptString(); // 0x3A4BC0

    static void *operator new(unsigned int size) { return gpNonGCPoolManager->Allocate(size); }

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
    void cpy(const char *text) { mString = text; }
};

// Wii: AptStringObject (type 0x2A), a String object wrapping a string value. PS2 vtable
// 0x4DF6A0, stored by the destructor (0x37B2C0). Its functions are in _Apt.h on Wii; the
// destructor inlines ~AptObject, so like AptScriptFunctionBase's it is not written here.
class AptStringObject : public AptObject {
public:
    AptString *mString; // 0x24

    AptStringObject(AptString *string);

    virtual AptValue *objectMemberLookup(AptValue *context, const EAStringC *name) const; // 0x37B3C8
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
