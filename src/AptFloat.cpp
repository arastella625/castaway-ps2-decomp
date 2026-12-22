#include "AptFloat.h"

void AptFloat::ClearPool()
{
    while (spFirstFree) {
        AptFloat *next = spFirstFree->mNextFree;
        spFirstFree->DestroyGCPointers();
        delete spFirstFree;
        spFirstFree = next;
    }
}

void AptFloat::DeleteThis()
{
    Destroy();
}

void AptFloat::ForceDelete()
{
    Destroy();
}

AptFloat::~AptFloat()
{
}

void AptFloat::operator delete(void *block, unsigned int size)
{
    gpNonGCPoolManager->Deallocate(block, size);
}
