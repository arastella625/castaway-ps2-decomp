// The functions of AptAnimation.h that other code inlines but the game also has out of line,
// after the rest of AptAnimation.cpp's.
#define APTANIMATION_DEFINES_INLINES
#define EASTRINGC_DEFER_INLINES
#include "AptAnimation.h"
#include "Apt.h"
#include "AptLinker.h"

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

void AptPseudoDataT::operator delete(void *block, unsigned int size)
{
    gpNonGCPoolManager->Deallocate(block, size);
}

void AptPseudoCIHT::operator delete(void *block, unsigned int size)
{
    gpNonGCPoolManager->Deallocate(block, size);
}

void AptPseudoDisplayList::operator delete(void *block, unsigned int size)
{
    gpNonGCPoolManager->Deallocate(block, size);
}

AptActionQueueC *AptAnimationPoolData::GetActionPool()
{
    return mActionQueue;
}

// The linker's and the saved inputs' destructors are Apt.cpp's; their members' are inline.
#ifdef NON_MATCHING
// 95 of 96 words aligned, all the same instructions: the game has a nop after the loop over the
// two local files, ours before the loop over the thingies. Six layouts of AptStringVector
// (the elements in a struct, a base class) give the same.
AptLinker::~AptLinker()
{
}
#endif

#ifdef NON_MATCHING
// 56 of 58 words aligned, all the same instructions: ours has its two nops inside the loops, the
// game before and after the second one.
AptSavedInputCheckpoints::~AptSavedInputCheckpoints()
{
}
#endif
