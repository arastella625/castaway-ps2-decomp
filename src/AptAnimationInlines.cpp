// The functions of AptAnimation.h that other code inlines but the game also has out of line,
// after the rest of AptAnimation.cpp's.
#define APTANIMATION_DEFINES_INLINES
#include "AptAnimation.h"
#include "Apt.h"

void AptIntervalTimer::cleanParams()
{
    int count = mParams.size();
    for (int i = 0; i < count; i++)
        mParams.pop();
}

void AptActionQueueC::operator delete(void *block, unsigned int size)
{
    gpNonGCPoolManager->Deallocate(block, size);
}

AptActionQueueC::AptActionPool *AptActionQueueC::GetNextItem(AptActionPool *item)
{
    return IncrementDequeLocation(item);
}
