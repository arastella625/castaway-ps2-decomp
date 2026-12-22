#ifndef APTMISCOBJECTS_H
#define APTMISCOBJECTS_H

#include "AptObject.h"

// Wii: AptMathObj (AptMiscObjects.cpp), Flash's Math object. The script methods' second
// argument is how many arguments are on the stack; with too few they return undefined.
class AptMathObj : public AptObject {
public:
    AptMathObj(); // not found yet

    static AptValue *sMethod_sin(AptValue *self, int count); // 0x39C5C8
    static AptValue *sMethod_cos(AptValue *self, int count); // 0x39C6C8
    static AptValue *sMethod_atan2(AptValue *self, int count); // 0x39C7C8
    static AptValue *sMethod_round(AptValue *self, int count); // 0x39C8F0
    static AptValue *sMethod_min(AptValue *self, int count); // 0x39CA20
    static AptValue *sMethod_max(AptValue *self, int count); // 0x39CB60
    static AptValue *sMethod_abs(AptValue *self, int count); // 0x39CCA0
    static AptValue *sMethod_acos(AptValue *self, int count); // 0x39CE78
    static AptValue *sMethod_asin(AptValue *self, int count); // 0x39CF78
    static AptValue *sMethod_atan(AptValue *self, int count); // 0x39D078
    static AptValue *sMethod_ceil(AptValue *self, int count); // 0x39D178
    static AptValue *sMethod_exp(AptValue *self, int count); // 0x39D278
    static AptValue *sMethod_floor(AptValue *self, int count); // 0x39D378
    static AptValue *sMethod_log(AptValue *self, int count); // 0x39D478
    static AptValue *sMethod_pow(AptValue *self, int count); // 0x39D578
    static AptValue *sMethod_random(AptValue *self, int count); // 0x39D6A0
    static AptValue *sMethod_sqrt(AptValue *self, int count); // 0x39D7A0
    static AptValue *sMethod_tan(AptValue *self, int count); // 0x39D898

    static void CleanNativeFunctions(); // 0x39B368
};

// Wii: AptKey (AptMiscObjects.cpp), Flash's Key object. Its methods report the input event the
// interpreter is handling, not the keyboard's state now.
class AptKey : public AptObject {
public:
    AptKey(); // not found yet

    static AptValue *sMethod_isDown(AptValue *self, int count);             // 0x39E3F0
    static AptValue *sMethod_isToggled(AptValue *self, int count);          // 0x39E5D0
    static AptValue *sMethod_getCode(AptValue *self, int count);            // 0x39E690
    static AptValue *sMethod_getAscii(AptValue *self, int count);           // 0x39E7A8
    static AptValue *sMethod_getController(AptValue *self, int count);      // 0x39E8E8
    static AptValue *sMethod_addListener(AptValue *self, int count);        // 0x39E9C0
    static AptValue *sMethod_removeListener(AptValue *self, int count);     // 0x39EB48
    static AptValue *sMethod_getAnalogStickInfo(AptValue *self, int count); // 0x39EE18

    static void CleanNativeFunctions(); // 0x39D998
};

// Wii: AptLoadVars (AptMiscObjects.cpp), variables loaded from a file.
class AptLoadVars : public AptObject {
public:
    AptLoadVars(); // not found yet

    static AptValue *sMethod_getBytesTotal(AptValue *self, int count);  // 0x3A0998
    static AptValue *sMethod_getBytesLoaded(AptValue *self, int count); // 0x3A0A78
    static AptValue *sMethod_toString(AptValue *self, int count);       // 0x3A0B58

    static void CleanNativeFunctions(); // 0x39FB80
};

#endif
