#ifndef STRINGPOOL_H
#define STRINGPOOL_H

#include "EAStringC.h"

// Wii: StringPool (Apt), the table of strings Apt looks up by code: member names such as
// "prototype" and the class names of the built-in objects. GetString is inlined on PS2 as
// an index into the table (AptValue::isMCInParentChain reads codes 0x5E and 0x64).
class AptString;

class StringPool {
public:
    // Wii: the AptStrings released for reuse, linked through mNextFree (AptString::Create).
    static AptString *spFirstFree; // 0x49F640
    static EAStringC sStrings[]; // 0x52AC18, name ours

    static void Initialize(int size); // 0x3B5358
    static void Teardown();           // 0x3BA788
    static void ClearTemporaryPool(); // 0x3BAD38

    static const EAStringC *GetString(int code) { return &sStrings[code]; }
};

#endif
