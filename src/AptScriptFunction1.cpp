// SetArgument calls the out-of-line copies of EAStringC's functions.
#define EASTRINGC_DEFER_INLINES
#include "AptScriptFunction1.h"
#include "AptScriptFunctionInlines.h"

AptScriptFunction1::AptScriptFunction1(AptScriptFunctionBase *parent, const AptAction_DefineFunction *definition, AptCIH *cih)
    : AptScriptFunctionBase((AptVirtualFunctionTable_Indices)0x2b, parent, cih, true)
{
    mDefinition = definition;
}

AptScriptFunction1::AptScriptFunction1(AptScriptFunction1 *other, AptCIH *cih)
    : AptScriptFunctionBase((AptVirtualFunctionTable_Indices)0x2b, other, cih)
{
    mDefinition = other->mDefinition;
}

AptScriptFunction1::~AptScriptFunction1()
{
}

const char *AptScriptFunction1::GetName() const
{
    return mDefinition->mName;
}

int AptScriptFunction1::GetNumArguments()
{
    return mDefinition->mNumArguments;
}

const unsigned char *AptScriptFunction1::GetByteCodeBase()
{
    return mDefinition->mByteCode;
}

int AptScriptFunction1::GetByteCodeSize()
{
    return mDefinition->mByteCodeSize;
}

// NON_MATCHING: 1 of 19 words (dr.ps1), and not from the source. The compiler writes the mask
// as one macro, `dli $6,0xffffffff`; our assembler expands it to `addiu -1; dsrl32` and the
// game's to `lui 0xffff; dsrl32`, the same value. An assembler habit like the loop padding
// in AptArray::_reserve. Tried: the struct as unsigned, pointers, ints, shorts and an array;
// the copy through a local, a pointer and field by field.
#ifdef NON_MATCHING
AptConstantPool AptScriptFunction1::GetConstantPool()
{
    return mDefinition->mConstantPool;
}
#endif

AptScriptFunctionBase *AptScriptFunction1::Duplicate(AptCIH *cih)
{
    return new AptScriptFunction1(this, cih);
}

void AptScriptFunction1::SetArgument(AptValue *value, int index)
{
    if (!spFrameStack)
        CreateFrameStack();
    EAStringC name(mDefinition->mArguments[index]);
    spFrameStack->SetInLocalScope(&name, value);
}
