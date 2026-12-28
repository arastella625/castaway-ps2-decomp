#ifndef APTSCRIPTFUNCTIONBASE_H
#define APTSCRIPTFUNCTIONBASE_H

#pragma interface

#include "AptObject.h"
#include "AptNativeHash.h"
#include "AptFrameStack.h"
#include "AptConstantPool.h"

#define APTSCRIPTFUNCTION_CPP APT_SOURCE_DIR "AptObject/AptScriptFunction.cpp"

class AptCIH;
struct AptInitParmsT;

// Wii: _AptScriptFunctionState, what SetupBeforeExecution saves for CleanupAfterExecution to
// restore. The game's __PRETTY_FUNCTION__ strings name it AptScriptFunctionState.
struct AptScriptFunctionState {
    AptFrameStack *mFrameStack; // 0x0: the caller's spFrameStack
    AptValue **mRegBlockBase;   // 0x4: the caller's register frame (AptScriptFunction2)
};

// Wii: AptScriptFunctionBase (AptScriptFunction.cpp), a function object made by
// DefineFunction, DefineFunction2 or a bytecode block. PS2 vtable 0x4F5FC8; 0x34 bytes (the
// destructor frees that much). The field names are the labels RegisterReferences passes.
class AptScriptFunctionBase : public AptObject {
public:
    AptCIH *mCIH;                // 0x24: "CIH"
    AptCIH *mParentAnim;         // 0x28: "ParentAnim", the root clip, zombie-counted
    AptFrameStack *mParentScope; // 0x2C: "ParentScope", the frame stack it closed over
    unsigned short mScopeSize;   // 0x30: the hash size its last frame stack reached

    AptScriptFunctionBase(AptVirtualFunctionTable_Indices type, AptScriptFunctionBase *parent, AptCIH *cih, bool newPrototype); // 0x3AF620
    // For Duplicate: shares the original's scope and prototypes.
    AptScriptFunctionBase(AptVirtualFunctionTable_Indices type, AptScriptFunctionBase *original, AptCIH *cih); // 0x3AF908

    virtual void PreDestroy();
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    // The game's copy (0x3AFB50) stores AptObject's vtable, not this one: ~AptObject was
    // inline there, and an out-of-line copy of an inline function is link-once, which the
    // verifier cannot read. With ~AptObject out of line it can't be matched.
    virtual ~AptScriptFunctionBase();
    virtual AptScriptFunctionBase *Duplicate(AptCIH *cih) = 0;
    virtual const char *GetName() const = 0;
    virtual int GetNumArguments() = 0;
    virtual const unsigned char *GetByteCodeBase() = 0;
    virtual int GetByteCodeSize() = 0;
    virtual AptConstantPool GetConstantPool() = 0;
    virtual void SetupBeforeExecution(AptScriptFunctionState *state, AptValue *thisValue);
    virtual void SetArgument(AptValue *value, int index) = 0;
    virtual void CleanupAfterExecution(AptScriptFunctionState *state);
    virtual void CreatingNestedFunction();

    // Wii: opens the local scope of a call: a frame stack over mParentScope.
    void CreateFrameStack(); // 0x3B0458
    // Out of line on Wii; inlined on PS2 (_FunctionAptActionDefineLocal2). Before the call's
    // frame stack exists, the scope the function closed over answers.
    int ExistsInLocalScope(const EAStringC *name)
    {
        if (!spFrameStack) {
            if (!mParentScope)
                return 0;
            return mParentScope->ExistsInLocalScope(name);
        }
        return spFrameStack->ExistsInLocalScope(name);
    }
    void SetInLocalScope(const EAStringC *name, AptValue *value)
    {
        if (!spFrameStack)
            CreateFrameStack();
        spFrameStack->SetInLocalScope(name, value);
    }
    AptValue *GetInScopeChain(const EAStringC *name)
    {
        if (!spFrameStack) {
            if (mParentScope)
                return mParentScope->GetInScopeChain(name);
            return 0;
        }
        return spFrameStack->GetInScopeChain(name);
    }
    int SetWhereExistsInScopeChain(const EAStringC *name, AptValue *value)
    {
        if (!spFrameStack) {
            if (!mParentScope)
                return 0;
            return mParentScope->SetWhereExistsInScopeChain(name, value);
        }
        return spFrameStack->SetWhereExistsInScopeChain(name, value);
    }

    static void InitializeStaticData(const AptInitParmsT &parms); // 0x3AF450
    static void ShutdownStaticData();                             // 0x3AF4E0
    static AptValue *GetRegisterValue(int index);
    static void SetRegisterValue(int index, AptValue *value);
    // Wii: opens an empty register frame above the current one, for a new execution.
    // Returns the old frame's base, which the caller gives back to PopStaticData.
    static void *PushStaticData(); // 0x3AF520
    // Wii: releases the frame's registers and returns to the frame that started at base.
    static void PopStaticData(void *base); // 0x3AF548

    static AptValue **spRegBlockBase;             // 0x49F5E0
    static AptValue **spRegBlockCurrentFrameBase; // 0x49F5E4
    static int snRegBlockCurrentFrameCount;       // 0x49F5E8
    static int snRegisterBlockSize;               // 0x49F5EC
    static AptFrameStack *spFrameStack;           // 0x49F5F0
};

#endif
