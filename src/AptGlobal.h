#ifndef APTGLOBAL_H
#define APTGLOBAL_H

#pragma interface

#include "AptObject.h"

// Wii: AptGlobal, the script's _global object. Only what is matched is declared.
class AptGlobal : public AptObject {
public:
    AptGlobal();
    AptValue *Lookup(const EAStringC *name) const { return mHash.Lookup(name); }

    virtual AptValue *objectMemberLookup(AptValue *context, const AptNativeString *name) const;
    virtual int objectMemberSet(AptValue *context, const AptNativeString *name, AptValue *value);
};

// Wii: AptGlobalExtensionObject, the functions and values the game adds to _global.
class AptGlobalExtensionObject : public AptObject {
public:
    AptGlobalExtensionObject();
    AptValue *Lookup(const EAStringC *name) const { return mHash.Lookup(name); }
};

extern AptGlobalExtensionObject *gpGlobalExtensionObject; // 0x49F5C8
extern AptGlobal *gpGlobalGlobalObject;                   // 0x49F5CC
extern AptValue *gpGlobalMathObject;                      // 0x52ABE4
extern AptValue *gpGlobalKeyObject;                       // 0x52ABE8
extern AptValue *gpGlobalStageObject;                     // 0x52ABF8
extern AptValue *gpGlobalStringObject;                    // 0x52AC0C

#endif
