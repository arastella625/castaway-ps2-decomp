// EAStringC's bodies come after SetArgument, which calls the out-of-line copies.
#define EASTRINGC_DEFER_INLINES
#include "AptScriptFunction2.h"
#include "AptScriptFunctionInlines.h"
#include "AptGlobal.h"
#include "AptCIH.h"
#include "StringPool.h"
#include "_Apt.h"

void AptScriptFunction2::SetArgument(AptValue *value, int index)
{
    if (mDefinition->mArguments[index].mRegister) {
        SetRegisterValue(mDefinition->mArguments[index].mRegister, value);
    } else {
        if (!spFrameStack)
            CreateFrameStack();
        EAStringC name(mDefinition->mArguments[index].mName);
        spFrameStack->SetInLocalScope(&name, value);
    }
}

#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"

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

// The preloads the compiler asked for, this, super, the root and so on, go into registers from
// 1 up, in this order. One local for both values: a second one costs a move.
void AptScriptFunction2::SetupBeforeExecution(AptScriptFunctionState *state, AptValue *thisValue)
{
    AptScriptFunctionBase::SetupBeforeExecution(state, thisValue);
    state->mRegBlockBase = spRegBlockCurrentFrameBase;
    spRegBlockCurrentFrameBase += snRegBlockCurrentFrameCount;
    snRegBlockCurrentFrameCount = 0;
    int reg = 1;
    AptValue *value;
    if (mDefinition->getDF2Flag(0)) {
        SetRegisterValue(1, mCIH->findChild(StringPool::GetString(0xa4), 0));
        reg = 2;
    }
    if (mDefinition->getDF2Flag(2))
        SetRegisterValue(reg++, gpUndefinedValue);
    if (mDefinition->getDF2Flag(4)) {
        value = thisValue->findChild(StringPool::GetString(0xa0), 0);
        if (!value || !value->getIsDefined())
            value = mCIH->findChild(StringPool::GetString(0xa0), 0);
        SetRegisterValue(reg++, value);
    }
    if (mDefinition->getDF2Flag(6)) {
        EAStringC name("_root");
        SetRegisterValue(reg, mCIH->findChild(&name, 0));
        reg++;
    }
    if (mDefinition->getDF2Flag(7)) {
        EAStringC name("_parent");
        value = mCIH->findChild(&name, 0);
        if (!value)
            value = gpUndefinedValue;
        SetRegisterValue(reg, value);
        reg++;
    }
    if (mDefinition->getDF2Flag(8))
        SetRegisterValue(reg, gpGlobalGlobalObject);
}
