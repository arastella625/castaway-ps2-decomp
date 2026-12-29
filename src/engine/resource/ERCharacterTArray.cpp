#include "engine/resource/ResourceTArray.h"

// Apart from ResourceTArray.cpp: the constructor and destructor that file has call this one.
// Aligned to 8, where the other character arrays ask for 16.
template <> inline int *TArray<int, TArrayERCharacterAllocator>::AllocateItems(int capacity)
{
    return (int *)_characterman.Alloc(capacity * sizeof(int), 8);
}

template <> void TArray<int, TArrayERCharacterAllocator>::SetSize(int count, int capacity)
{
    SetSizeBody(count, capacity);
}
