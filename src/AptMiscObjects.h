#ifndef APTMISCOBJECTS_H
#define APTMISCOBJECTS_H

#pragma interface

#include "AptObject.h"

// Wii: AptMathObj (AptMiscObjects.cpp), Flash's Math object. The script methods' second
// argument is how many arguments are on the stack; with too few they return undefined.
class AptMathObj : public AptObject {
public:
    // Out of line on Wii; inlined on PS2 (AptValueInitialize).
    AptMathObj() : AptObject((AptVirtualFunctionTable_Indices)0x17, 8) { setGCRoot(1); }

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const; // 0x39B778
    virtual ~AptMathObj(); // 0x3A14B0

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

    // The methods' objects, made as scripts ask for them.
    static AptValue *psMethod_sin; // 0x49EA98
    static AptValue *psMethod_cos; // 0x49EA9C
    static AptValue *psMethod_atan2; // 0x49EAA0
    static AptValue *psMethod_round; // 0x49EAA4
    static AptValue *psMethod_min; // 0x49EAA8
    static AptValue *psMethod_max; // 0x49EAAC
    static AptValue *psMethod_abs; // 0x49EAB0
    static AptValue *psMethod_acos; // 0x49EAB4
    static AptValue *psMethod_asin; // 0x49EAB8
    static AptValue *psMethod_atan; // 0x49EABC
    static AptValue *psMethod_ceil; // 0x49EAC0
    static AptValue *psMethod_exp; // 0x49EAC4
    static AptValue *psMethod_floor; // 0x49EAC8
    static AptValue *psMethod_log; // 0x49EACC
    static AptValue *psMethod_pow; // 0x49EAD0
    static AptValue *psMethod_random; // 0x49EAD4
    static AptValue *psMethod_sqrt; // 0x49EAD8
    static AptValue *psMethod_tan; // 0x49EADC
};

// Wii: AptKey (AptMiscObjects.cpp), Flash's Key object. Its methods report the input event the
// interpreter is handling, not the keyboard's state now.
class AptKey : public AptObject {
public:
    // Out of line on Wii; inlined on PS2 (AptValueInitialize).
    AptKey() : AptObject((AptVirtualFunctionTable_Indices)0x18, 8) { setGCRoot(1); }

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const; // 0x39DB78
    virtual ~AptKey(); // 0x3A1520

    static AptValue *sMethod_isDown(AptValue *self, int count);             // 0x39E3F0
    static AptValue *sMethod_isToggled(AptValue *self, int count);          // 0x39E5D0
    static AptValue *sMethod_getCode(AptValue *self, int count);            // 0x39E690
    static AptValue *sMethod_getAscii(AptValue *self, int count);           // 0x39E7A8
    static AptValue *sMethod_getController(AptValue *self, int count);      // 0x39E8E8
    static AptValue *sMethod_addListener(AptValue *self, int count);        // 0x39E9C0
    static AptValue *sMethod_removeListener(AptValue *self, int count);     // 0x39EB48
    static AptValue *sMethod_getAnalogStickInfo(AptValue *self, int count); // 0x39EE18

    static void CleanNativeFunctions(); // 0x39D998

    // The methods' objects, made as scripts ask for them.
    static AptValue *psMethod_isDown; // 0x49EAE0
    static AptValue *psMethod_isToggled; // 0x49EAE4
    static AptValue *psMethod_getCode; // 0x49EAE8
    static AptValue *psMethod_getController; // 0x49EAF0
    static AptValue *psMethod_addListener; // 0x49EAF4
    static AptValue *psMethod_removeListener; // 0x49EAF8
    static AptValue *psMethod_getAnalogStickInfo; // 0x49EAFC
    static AptValue *psMethod_getAscii; // 0x49EAEC
};

// Wii: AptStage (AptMiscObjects.cpp), Flash's Stage object: the size of the screen.
class AptStage : public AptObject {
public:
    // Out of line on Wii; inlined on PS2 (AptValueInitialize).
    AptStage() : AptObject((AptVirtualFunctionTable_Indices)0x27, 8) { setGCRoot(1); }

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const; // 0x3A12D8
    virtual ~AptStage(); // 0x3A1598
};

// Wii: AptLoadVars (AptMiscObjects.cpp), variables loaded from a file.
class AptLoadVars : public AptObject {
public:
    int mLoaded; // 0x24

    AptLoadVars() : AptObject((AptVirtualFunctionTable_Indices)0x23, 8) { mLoaded = 0; }

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const; // 0x39F468
    virtual ~AptLoadVars(); // 0x39FB10

    static AptValue *sMethod_load(AptValue *self, int count);           // 0x39FCF0
    static AptValue *sMethod_send(AptValue *self, int count);           // 0x3A00A8
    static AptValue *sMethod_sendAndLoad(AptValue *self, int count);    // 0x3A03E8
    static AptValue *sMethod_getBytesTotal(AptValue *self, int count);  // 0x3A0998
    static AptValue *sMethod_getBytesLoaded(AptValue *self, int count); // 0x3A0A78
    static AptValue *sMethod_toString(AptValue *self, int count);       // 0x3A0B58

    static void CleanNativeFunctions(); // 0x39FB80

    // The methods' objects, made as scripts ask for them.
    static AptValue *psMethod_load; // 0x49EB00
    static AptValue *psMethod_send; // 0x49EB04
    static AptValue *psMethod_sendAndLoad; // 0x49EB08
    static AptValue *psMethod_getBytesTotal; // 0x49EB0C
    static AptValue *psMethod_getBytesLoaded; // 0x49EB10
    static AptValue *psMethod_toString; // 0x49EB14
};

// Wii: AptError (type 0x29), Flash's Error object. PS2 vtable 0x4E9638; 44 bytes.
class AptError : public AptObject {
public:
    EAStringC mMessage; // 0x24
    EAStringC mName;    // 0x28

    AptError() : AptObject((AptVirtualFunctionTable_Indices)0x29, 8), mMessage("Error"), mName("Error") {}
    AptError(EAStringC message)
        : AptObject((AptVirtualFunctionTable_Indices)0x29, 8), mMessage(message), mName("Error")
    {
    }

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const; // 0x3A0C98
    virtual int objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value); // 0x3A0F60
    virtual ~AptError(); // 0x3A1060

    static AptValue *sMethod_toString(AptValue *self, int count); // 0x3A1138

    static void CleanNativeFunctions(); // 0x3A1278

    // The methods' objects, made as scripts ask for them.
    static AptValue *psMethod_toString; // 0x49EB18
};

// Wii: AptMovieClip (type 0x1E), what a script's own "new MovieClip" makes: an object with no
// clip behind it.
class AptMovieClip : public AptObject {
public:
    AptMovieClip() : AptObject((AptVirtualFunctionTable_Indices)0x1e, 8) {}
    virtual ~AptMovieClip(); // 0x37B430
};

#endif
