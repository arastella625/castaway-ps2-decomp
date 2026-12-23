#include "AptInteger.h"

void AptInteger::ClearPool()
{
    while (spFirstFree) {
        AptInteger *next = spFirstFree->mNextFree;
        spFirstFree->DestroyGCPointers();
        delete spFirstFree;
        spFirstFree = next;
    }
}

void AptInteger::DeleteThis()
{
    Destroy();
}

void AptInteger::ForceDelete()
{
    Destroy();
}

AptInteger::~AptInteger()
{
}

void AptInteger::operator delete(void *block, unsigned int size)
{
    gpNonGCPoolManager->Deallocate(block, size);
}
