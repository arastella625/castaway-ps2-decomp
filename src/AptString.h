#ifndef APTSTRING_H
#define APTSTRING_H

#pragma interface

#include "AptValueGC.h"
#include "AptObject.h"

// Wii: AptString, a string value (type 1): a garbage-collected value holding an EAStringC.
class AptString : public AptValueGC {
public:
    static void CleanNativeFunctions(); // 0x3A4DA0
    EAStringC mString; // 0xC

    EAStringC *GetInternalString() { return &mString; }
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
