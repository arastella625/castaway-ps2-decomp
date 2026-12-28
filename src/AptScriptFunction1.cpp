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

AptConstantPool AptScriptFunction1::GetConstantPool()
{
    return mDefinition->mConstantPool;
}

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
