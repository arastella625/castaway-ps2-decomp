#include "AptScriptFunction2.h"

AptScriptFunction2::AptScriptFunction2(AptScriptFunctionBase *parent, const AptAction_DefineFunction2 *definition, AptCIH *cih)
    : AptScriptFunctionBase((AptVirtualFunctionTable_Indices)0x2c, parent, cih, true)
{
    mDefinition = definition;
}

AptScriptFunction2::AptScriptFunction2(AptScriptFunction2 *other, AptCIH *cih)
    : AptScriptFunctionBase((AptVirtualFunctionTable_Indices)0x2c, other, cih)
{
    mDefinition = other->mDefinition;
}

AptScriptFunction2::~AptScriptFunction2()
{
}

const char *AptScriptFunction2::GetName() const
{
    return mDefinition->mName;
}

int AptScriptFunction2::GetNumArguments()
{
    return mDefinition->mNumArguments;
}

const unsigned char *AptScriptFunction2::GetByteCodeBase()
{
    return mDefinition->mByteCode;
}

int AptScriptFunction2::GetByteCodeSize()
{
    return mDefinition->mByteCodeSize;
}

// NON_MATCHING: 1 of 19 words (dr.ps1), and not from the source. The compiler writes the mask
// as one macro, `dli $6,0xffffffff`; our assembler expands it to `addiu -1; dsrl32` and the
// game's to `lui 0xffff; dsrl32`, the same value. An assembler habit like the loop padding
// in AptArray::_reserve. Tried: the struct as unsigned, pointers, ints, shorts and an array;
// the copy through a local, a pointer and field by field.
#ifdef NON_MATCHING
AptConstantPool AptScriptFunction2::GetConstantPool()
{
    return mDefinition->mConstantPool;
}
#endif

AptScriptFunctionBase *AptScriptFunction2::Duplicate(AptCIH *cih)
{
    return new AptScriptFunction2(this, cih);
}
// DefineFunction2 functions keep their registers in a frame of the shared register block:
// release them and step back to the caller's frame.
void AptScriptFunction2::CleanupAfterExecution(AptScriptFunctionState *state)
{
    AptScriptFunctionBase::CleanupAfterExecution(state);
    for (int i = 0; i < snRegBlockCurrentFrameCount; i++) {
        AptValue *value = spRegBlockCurrentFrameBase[i];
        spRegBlockCurrentFrameBase[i] = gpUndefinedValue;
        value->Release(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0x359);
    }
    snRegBlockCurrentFrameCount = spRegBlockCurrentFrameBase - state->mRegBlockBase;
    spRegBlockCurrentFrameBase = state->mRegBlockBase;
}