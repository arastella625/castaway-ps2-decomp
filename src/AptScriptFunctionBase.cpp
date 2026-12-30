#include "AptScriptFunctionBase.h"
#include "AptCIH.h"
#include "AptFrameStack.h"
#include "AptAnimation.h"
#include "_Apt.h"
#include "Apt.h"
#define APTSCRIPTFUNCTION_OUT_OF_LINE
#include "AptScriptFunctionInlines.h"

void AptScriptFunctionBase::InitializeStaticData(const AptInitParmsT &parms)
{
    snRegisterBlockSize = parms.mRegisterBlockSize;
    spRegBlockBase = new AptValue *[snRegisterBlockSize];
    spRegBlockCurrentFrameBase = spRegBlockBase;
    for (int i = 0; i < snRegisterBlockSize; i++)
        spRegBlockBase[i] = gpUndefinedValue;
    snRegBlockCurrentFrameCount = 0;
}

void AptScriptFunctionBase::ShutdownStaticData()
{
    delete[] spRegBlockBase;
    spRegBlockBase = 0;
    spRegBlockCurrentFrameBase = 0;
}

// A new function: its scope is what the function being defined in has now, and it gets a
// prototype object of its own.
AptScriptFunctionBase::AptScriptFunctionBase(AptVirtualFunctionTable_Indices type, AptScriptFunctionBase *parent, AptCIH *cih, bool newPrototype)
    : AptObject(type, 8)
{
    mCIH = cih;
    mParentAnim = 0;
    mParentScope = 0;
    mScopeSize = 0;
    if (parent) {
        parent->CreatingNestedFunction();
        mParentScope = spFrameStack;
        if (mParentScope)
            mParentScope->AddRef(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0xfa);
    }
    if (cih->isCIH(false))
        mParentAnim = mCIH->getRootAnimation();
    else
        mParentAnim = _AptGetAnimationAtLevel(0);
    mCIH->AddRef(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0x103);
    mParentAnim->AddRef(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0x104);
    mParentAnim->incZombieCount();
    if (newPrototype) {
        AptPrototype *prototype = new AptPrototype;
        mHash.SetPrototype(prototype);
        prototype->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
    }
}

AptScriptFunctionBase::AptScriptFunctionBase(AptVirtualFunctionTable_Indices type, AptScriptFunctionBase *original, AptCIH *cih)
    : AptObject(type, 8)
{
    mCIH = cih;
    mParentAnim = 0;
    mScopeSize = 0;
    mParentScope = original->mParentScope;
    if (cih->isCIH(false))
        mParentAnim = mCIH->getRootAnimation();
    else
        mParentAnim = _AptGetAnimationAtLevel(0);
    if (mParentScope)
        mParentScope->AddRef(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0x13d);
    mCIH->AddRef(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0x13e);
    mParentAnim->AddRef(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0x13f);
    mParentAnim->incZombieCount();
    mHash.SetPrototype(original->mHash.GetPrototype());
    mHash.Set__Proto__(original->mHash.Get__Proto__());
}

void AptScriptFunctionBase::PreDestroy()
{
}

void AptScriptFunctionBase::RegisterReferences() const
{
    AptObject::RegisterReferences();
    if (mParentScope)
        sReferenceRegistrationCb(this, mParentScope, "ParentScope");
    if (mCIH)
        sReferenceRegistrationCb(this, mCIH, "CIH");
    if (mParentAnim)
        sReferenceRegistrationCb(this, mParentAnim, "ParentAnim");
}

void AptScriptFunctionBase::DestroyGCPointers()
{
    if (mParentScope)
        mParentScope->Release(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0x23e);
    mParentScope = 0;
    mCIH->Release(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0x240);
    mCIH = 0;
    mParentAnim->decZombieCount();
    mParentAnim->Release(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0x24e);
    mParentAnim = 0;
    AptObject::DestroyGCPointers();
}

// A call starts with no local scope; CleanupAfterExecution puts the caller's back.
void AptScriptFunctionBase::SetupBeforeExecution(AptScriptFunctionState *state, AptValue *thisValue)
{
    state->mFrameStack = spFrameStack;
    spFrameStack = 0;
}

void AptScriptFunctionBase::CleanupAfterExecution(AptScriptFunctionState *state)
{
    if (spFrameStack) {
        // Remembered so the next call's frame stack starts at the size this one needed.
        mScopeSize = spFrameStack->GetNativeHashVirtual()->GetHashSize();
        spFrameStack->Release(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0x290);
    }
    spFrameStack = state->mFrameStack;
}

AptValue *AptScriptFunctionBase::GetRegisterValue(int index)
{
    return spRegBlockCurrentFrameBase[index];
}

void AptScriptFunctionBase::SetRegisterValue(int index, AptValue *value)
{
    if (index + 1 > snRegBlockCurrentFrameCount)
        snRegBlockCurrentFrameCount = index + 1;
    AptValue *old = spRegBlockCurrentFrameBase[index];
    spRegBlockCurrentFrameBase[index] = value;
    value->AddRef(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0x2d9);
    old->Release(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0x2da);
}

// The old base is returned: both builds leave it in the return register, and the register
// choice only matches with the return.
void *AptScriptFunctionBase::PushStaticData()
{
    AptValue **base = spRegBlockCurrentFrameBase;
    spRegBlockCurrentFrameBase += snRegBlockCurrentFrameCount;
    snRegBlockCurrentFrameCount = 0;
    return base;
}

void AptScriptFunctionBase::PopStaticData(void *base)
{
    for (int i = 0; i < snRegBlockCurrentFrameCount; i++) {
        AptValue *value = spRegBlockCurrentFrameBase[i];
        spRegBlockCurrentFrameBase[i] = gpUndefinedValue;
        value->Release(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_CPP, 0xce);
    }
    snRegBlockCurrentFrameCount = spRegBlockCurrentFrameBase - (AptValue **)base;
    spRegBlockCurrentFrameBase = (AptValue **)base;
}

void AptFrameStack::DestroyGCPointers()
{
    if (mParent)
        mParent->Release(__PRETTY_FUNCTION__, APTFRAMESTACK_H_FILE, 0x85);
    AptValueWithHash::DestroyGCPointers();
}

void AptFrameStack::RegisterReferences() const
{
    if (mParent)
        sReferenceRegistrationCb(this, mParent, "ParentScope");
    AptValueWithHash::RegisterReferences();
}

AptScriptFunctionBase::~AptScriptFunctionBase()
{
}

AptFrameStack::~AptFrameStack()
{
}