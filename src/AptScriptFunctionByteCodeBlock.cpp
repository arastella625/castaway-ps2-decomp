#include "AptScriptFunctionByteCodeBlock.h"

// NON_MATCHING: 2 words (dr.ps1). The game stores the size (+0x38) before the bytecode pointer
// (+0x34), and its vtable address is built between them. Tried: a member-initializer list for
// all four fields and for three, and the body's stores in six orders.
#ifdef NON_MATCHING
AptScriptFunctionByteCodeBlock::AptScriptFunctionByteCodeBlock(const unsigned char *byteCode, int size, AptConstantPool pool, const char *name, AptCIH *cih, AptScriptFunctionBase *parent)
    : AptScriptFunctionBase((AptVirtualFunctionTable_Indices)0x2d, parent, cih, false)
{
    mByteCode = byteCode;
    mByteCodeSize = size;
    mName = name;
    mConstantPool = pool;
}
#endif

const char *AptScriptFunctionByteCodeBlock::GetName() const
{
    return mName;
}

int AptScriptFunctionByteCodeBlock::GetNumArguments()
{
    return 0;
}

const unsigned char *AptScriptFunctionByteCodeBlock::GetByteCodeBase()
{
    return mByteCode;
}

int AptScriptFunctionByteCodeBlock::GetByteCodeSize()
{
    return mByteCodeSize;
}

// NON_MATCHING: 1 of 18 words (dr.ps1), and not from the source. The compiler writes the mask
// as one macro, `dli $6,0xffffffff`; our assembler expands it to `addiu -1; dsrl32` and the
// game's to `lui 0xffff; dsrl32`, the same value. An assembler habit like the loop padding
// in AptArray::_reserve. Tried: the struct as unsigned, pointers, ints, shorts and an array;
// in AptScriptFunction1's copy, the copy through a local, a pointer and field by field.
#ifdef NON_MATCHING
AptConstantPool AptScriptFunctionByteCodeBlock::GetConstantPool()
{
    return mConstantPool;
}
#endif

void AptScriptFunctionByteCodeBlock::SetArgument(AptValue *value, int index)
{
}

AptScriptFunctionBase *AptScriptFunctionByteCodeBlock::Duplicate(AptCIH *cih)
{
    return 0;
}

AptScriptFunctionByteCodeBlock::~AptScriptFunctionByteCodeBlock()
{
}