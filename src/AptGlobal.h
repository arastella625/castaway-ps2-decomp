#ifndef APTGLOBAL_H
#define APTGLOBAL_H

#pragma interface

#include "AptObject.h"

// Wii: AptGlobal, the script's _global object. Only what is matched is declared.
class AptGlobal : public AptObject {
public:
    // Out of line on Wii; inlined on PS2 (AptValueInitialize).
    AptGlobal() : AptObject((AptVirtualFunctionTable_Indices)0x19, 0xb) { setGCRoot(1); }
    AptValue *Lookup(const EAStringC *name) const { return mHash.Lookup(name); }

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const;
    virtual int objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value);
    virtual ~AptGlobal(); // 0x3ADAE8
};

// Wii: AptGlobalExtensionObject, the functions and values the game adds to _global.
class AptGlobalExtensionObject : public AptObject {
public:
    // Out of line on Wii; inlined on PS2 (AptValueInitialize).
    AptGlobalExtensionObject() : AptObject((AptVirtualFunctionTable_Indices)0x26, 8) { setGCRoot(1); }
    AptValue *Lookup(const EAStringC *name) const { return mHash.Lookup(name); }
    virtual ~AptGlobalExtensionObject(); // 0x3ACAD8
};

extern AptGlobalExtensionObject *gpGlobalExtensionObject; // 0x49F5C8
extern AptGlobal *gpGlobalGlobalObject;                   // 0x49F5CC
// The functions a script calls without an object, made by AptValueInitialize.
extern AptValue *gpCBsetInterval;                         // 0x52ABC8
extern AptValue *gpCBclearInterval;                       // 0x52ABCC
extern AptValue *gpCBisNaN;                               // 0x52ABD0
extern AptValue *gpCBunescape;                            // 0x52ABD4
extern AptValue *gpCBescape;                              // 0x52ABD8
extern AptValue *gpCBboolean;                             // 0x52ABDC
extern AptValue *gpASSetPropFlags;                        // 0x52ABE0
extern AptValue *gpGlobalMathObject;                      // 0x52ABE4
extern AptValue *gpGlobalKeyObject;                       // 0x52ABE8
extern AptValue *gpGlobalStageObject;                     // 0x52ABF8
extern AptValue *gpGlobalStringObject;                    // 0x52AC0C

#endif
