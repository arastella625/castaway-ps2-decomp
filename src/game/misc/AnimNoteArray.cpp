#include "base/core/TArray.h"
#include "engine/resource/ERAnim.h"

// The notes' block is aligned to 8, not the allocator's 16.
template <> inline EAnimNote *TArray<EAnimNote, TArrayERAnimAllocator>::AllocateItems(int capacity)
{
    return (EAnimNote *)_animman.Alloc((unsigned long)(capacity * sizeof(EAnimNote)), 8);
}

template <> void TArray<EAnimNote, TArrayERAnimAllocator>::SetSize(int count, int capacity)
{
    SetSizeBody(count, capacity);
}
