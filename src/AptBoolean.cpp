#include "AptBoolean.h"

void AptBoolean::ClearPool()
{
    while (spFirstFree) {
        AptBoolean *next = spFirstFree->mNextFree;
        spFirstFree->DestroyGCPointers();
        delete spFirstFree;
        spFirstFree = next;
    }
}

void AptBoolean::DeleteThis()
{
    Destroy();
}

void AptBoolean::ForceDelete()
{
    Destroy();
}

AptBoolean::~AptBoolean()
{
}

void AptBoolean::operator delete(void *block, unsigned int size)
{
    gpNonGCPoolManager->Deallocate(block, size);
}
