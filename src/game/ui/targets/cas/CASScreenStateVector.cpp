#include "common/EASTLVector.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"

// The stack of screens the player can go back to.
VECTOR_INSERT(CASTargetTSC6::CASUIScreenState, InlineAllocate, ElementCopy)

template <>
bool eastl::vector<CASTargetTSC6::CASUIScreenState, eastl::allocator>::empty() const
{
    return mpBegin == mpEnd;
}
