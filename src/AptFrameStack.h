#ifndef APTFRAMESTACK_H
#define APTFRAMESTACK_H

#pragma interface

#include "AptValueWithHash.h"

// Wii: AptFrameStack (AptActionInterpreter.cpp), a function's local scope chain. The Wii
// vtable has AptValueWithHash's hash slots and its own DestroyGCPointers, RegisterReferences
// and destructor. Only what callers use is declared.
class AptFrameStack : public AptValueWithHash {
};

#endif
