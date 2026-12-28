#include "base/core/TArray.h"
#include "common/EString.h"

// The game's out-of-line copies of TArray for strings.
template <> TArray<EString, TArrayDefaultAllocator>::TArray()
{
    Init();
}

template <> TArray<EString, TArrayDefaultAllocator>::~TArray()
{
    Deallocate();
}
