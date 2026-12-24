#ifndef APTSCRIPTFUNCTIONINLINES_H
#define APTSCRIPTFUNCTIONINLINES_H

#include "AptScriptFunctionBase.h"

// The frame stack's constructors and the function that calls them, for the files that inline
// them. The game also has an out-of-line copy of CreateFrameStack (0x3B0458), which
// AptScriptFunctionBase.cpp defines by setting APTSCRIPTFUNCTION_OUT_OF_LINE.
#ifndef APTSCRIPTFUNCTION_OUT_OF_LINE
#define APTSCRIPTFUNCTION_INLINE inline
#else
#define APTSCRIPTFUNCTION_INLINE
#endif

#define APTFRAMESTACK_H_FILE APT_SOURCE_DIR "AptFrameStack.h"
#define APTSCRIPTFUNCTION_H_FILE APT_SOURCE_DIR "AptObject/AptScriptFunction.h"

inline AptFrameStack::AptFrameStack(AptFrameStack *parent)
    : AptValueWithHash((AptVirtualFunctionTable_Indices)0x14, 4), mParent(parent)
{
    if (mParent)
        mParent->AddRef(__PRETTY_FUNCTION__, APTFRAMESTACK_H_FILE, 0x30);
}

inline AptFrameStack::AptFrameStack(AptFrameStack *parent, int size)
    : AptValueWithHash((AptVirtualFunctionTable_Indices)0x14, size), mParent(parent)
{
    if (mParent)
        mParent->AddRef(__PRETTY_FUNCTION__, APTFRAMESTACK_H_FILE, 0x38);
}

APTSCRIPTFUNCTION_INLINE void AptScriptFunctionBase::CreateFrameStack()
{
    if (mScopeSize)
        spFrameStack = new AptFrameStack(mParentScope, mScopeSize);
    else
        spFrameStack = new AptFrameStack(mParentScope);
    spFrameStack->AddRef(__PRETTY_FUNCTION__, APTSCRIPTFUNCTION_H_FILE, 0xd6);
}

#endif
