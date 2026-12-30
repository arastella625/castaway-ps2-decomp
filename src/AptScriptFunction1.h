#ifndef APTSCRIPTFUNCTION1_H
#define APTSCRIPTFUNCTION1_H

#pragma interface

#include "AptScriptFunctionBase.h"

// Wii: AptAction_DefineFunction, the loaded form of an ActionDefineFunction record. Only the
// fields the getters read.
struct AptAction_DefineFunction {
    const char *mName;             // 0x00
    int mNumArguments;             // 0x04
    const char **mArguments;       // 0x08: their names
    int mByteCodeSize;             // 0x0C
    AptConstantPool mConstantPool; // 0x10
    unsigned char mByteCode[4];    // 0x18: the body follows the record
};

// Wii: AptScriptFunction1, a function from ActionDefineFunction (value type 0x2B). PS2 vtable
// 0x4F5EF0, stored by both constructors and the destructor (0x3AFD10); 0x38 bytes.
class AptScriptFunction1 : public AptScriptFunctionBase {
public:
    const AptAction_DefineFunction *mDefinition; // 0x34

    AptScriptFunction1(AptScriptFunctionBase *parent, const AptAction_DefineFunction *definition, AptCIH *cih);
    AptScriptFunction1(AptScriptFunction1 *other, AptCIH *cih);
    virtual ~AptScriptFunction1();
    virtual AptScriptFunctionBase *Duplicate(AptCIH *cih);
    virtual const char *GetName() const;
    virtual int GetNumArguments();
    virtual const unsigned char *GetByteCodeBase();
    virtual int GetByteCodeSize();
    virtual AptConstantPool GetConstantPool();
    virtual void SetArgument(AptValue *value, int index);
};

#endif