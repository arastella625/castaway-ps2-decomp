#ifndef APTSCRIPTFUNCTION2_H
#define APTSCRIPTFUNCTION2_H

#pragma interface

#include "AptScriptFunctionBase.h"

// Wii: AptAction_DefineFunction2, the loaded form of an ActionDefineFunction2 record. Only the
// fields the getters read.
struct AptAction_DefineFunction2 {
    const char *mName;             // 0x00
    int mNumArguments;             // 0x04
    u8 pad_0x8[0x8];
    int mByteCodeSize;             // 0x10
    AptConstantPool mConstantPool; // 0x14
    unsigned char mByteCode[4];    // 0x1C: the body follows the record
};

// Wii: AptScriptFunction2, a function from ActionDefineFunction2 (value type 0x2C). PS2 vtable
// 0x4F5E18, stored by both constructors and the destructor (0x3AFD70); 0x38 bytes.
class AptScriptFunction2 : public AptScriptFunctionBase {
public:
    const AptAction_DefineFunction2 *mDefinition; // 0x34

    AptScriptFunction2(AptScriptFunctionBase *parent, const AptAction_DefineFunction2 *definition, AptCIH *cih);
    AptScriptFunction2(AptScriptFunction2 *other, AptCIH *cih);
    virtual ~AptScriptFunction2();
    virtual AptScriptFunctionBase *Duplicate(AptCIH *cih);
    virtual const char *GetName() const;
    virtual int GetNumArguments();
    virtual const unsigned char *GetByteCodeBase();
    virtual int GetByteCodeSize();
    virtual AptConstantPool GetConstantPool();
    virtual void SetupBeforeExecution(AptScriptFunctionState *state, AptValue *thisValue);
    virtual void SetArgument(AptValue *value, int index);
    virtual void CleanupAfterExecution(AptScriptFunctionState *state);
};

#endif