#include "AptValueGCAllocator.h"
#include "_Apt.h"

inline void AptValueVector::operator delete(void *block, unsigned int size)
{
    gpNonGCPoolManager->Deallocate(block, size);
}

AptValueVector::AptValueVector(int capacity)
{
    mCapacity = capacity;
    mCount = 0;
    mValues = (AptValue **)gpNonGCPoolManager->Allocate(capacity * sizeof(AptValue *));
}

AptValueVector::~AptValueVector()
{
    gpNonGCPoolManager->Deallocate(mValues, mCapacity * sizeof(AptValue *));
}

// Empties the release list: a value something took a reference to since only leaves the list, the
// others are deleted.
void AptValueVector::ReleaseValues()
{
    while (mCount) {
        AptValue *value = PopValue();
        if (value->getRefCount())
            value->ClearReleaseAtEnd();
        else
            value->ForceDelete();
    }
}
