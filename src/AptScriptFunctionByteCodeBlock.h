#ifndef APTSCRIPTFUNCTIONBYTECODEBLOCK_H
#define APTSCRIPTFUNCTIONBYTECODEBLOCK_H

#pragma interface

#include "AptScriptFunctionBase.h"

// Wii: AptScriptFunctionByteCodeBlock, a nameless block of bytecode run as a function (value
// type 0x2D): it has no arguments and Duplicate returns nothing. PS2 vtable 0x4F5D40, stored
// by the constructor (0x3B03B8) and the destructor (0x3B0D50); 0x48 bytes.
class AptScriptFunctionByteCodeBlock : public AptScriptFunctionBase {
public:
    const unsigned char *mByteCode; // 0x34
    int mByteCodeSize;              // 0x38
    const char *mName;              // 0x3C
    AptConstantPool mConstantPool;  // 0x40

    AptScriptFunctionByteCodeBlock(const unsigned char *byteCode, int size, AptConstantPool pool, const char *name, AptCIH *cih, AptScriptFunctionBase *parent);
    virtual ~AptScriptFunctionByteCodeBlock();
    virtual AptScriptFunctionBase *Duplicate(AptCIH *cih);
    virtual const char *GetName() const;
    virtual int GetNumArguments();
    virtual const unsigned char *GetByteCodeBase();
    virtual int GetByteCodeSize();
    virtual AptConstantPool GetConstantPool();
    virtual void SetArgument(AptValue *value, int index);
};

#endif