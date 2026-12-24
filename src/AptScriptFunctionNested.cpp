#include "AptScriptFunctionInlines.h"

// A function defined inside a call closes over the call's scope, so that has to exist. Apart
// from AptScriptFunctionBase.cpp because CreateFrameStack is inlined here.
void AptScriptFunctionBase::CreatingNestedFunction()
{
    if (!spFrameStack)
        CreateFrameStack();
}
