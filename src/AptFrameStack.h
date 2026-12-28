#ifndef APTFRAMESTACK_H
#define APTFRAMESTACK_H

#pragma interface

#include "AptValueWithHash.h"

// Wii: AptFrameStack (AptActionInterpreter.cpp), a function's local scope chain. The Wii
// vtable has AptValueWithHash's hash slots and its own DestroyGCPointers, RegisterReferences
// and destructor. Only what callers use is declared. PS2 vtable 0x4F60A0; 0x24 bytes.
//
// The game passes AptFrameStack.h as the file of its virtuals, so they were inline there; their
// copies sit in AptScriptFunction.cpp's code (0x3B0DB0 to 0x3B0E50), and are written out of
// line in AptScriptFunctionBase.cpp to be emitted the same way.
class AptFrameStack : public AptValueWithHash {
public:
    AptFrameStack *mParent; // 0x20: "ParentScope"

    AptFrameStack(AptFrameStack *parent);
    AptFrameStack(AptFrameStack *parent, int size);

    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    virtual ~AptFrameStack();

    // Out of line on Wii; inlined on PS2 (_FunctionAptActionDefineLocal2).
    int ExistsInLocalScope(const EAStringC *name) { return mHash.Lookup(name) != 0; }
    void SetInLocalScope(const EAStringC *name, AptValue *value) { mHash.Set(name, value); }
    // The nearest scope that has the name answers.
    AptValue *GetInScopeChain(const EAStringC *name)
    {
        AptFrameStack *scope = this;
        do {
            AptValue *value = scope->mHash.Lookup(name);
            if (value)
                return value;
            scope = scope->mParent;
        } while (scope);
        return 0;
    }
    int SetWhereExistsInScopeChain(const EAStringC *name, AptValue *value)
    {
        AptFrameStack *scope = this;
        do {
            if (scope->mHash.Lookup(name)) {
                scope->mHash.Set(name, value);
                return 1;
            }
            scope = scope->mParent;
        } while (scope);
        return 0;
    }
};

#endif
