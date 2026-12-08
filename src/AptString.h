#ifndef APTSTRING_H
#define APTSTRING_H

#include "AptValueGC.h"
#include "AptObject.h"

// Wii: AptString, a string value (type 1): a garbage-collected value holding an EAStringC.
class AptString : public AptValueGC {
public:
    EAStringC mString; // 0xC

    EAStringC *GetInternalString() { return &mString; }
};

// Wii: AptStringObject (type 0x2A), a String object wrapping a string value.
class AptStringObject : public AptObject {
public:
    AptString *mString; // 0x24
};

// Wii: the string itself, or the one a String object wraps; no type test beyond that.
inline AptString *AptValue::c_string() const
{
    if (getVtblIndex() == 1)
        return (AptString *)this;
    return ((AptStringObject *)this)->mString;
}

#endif
