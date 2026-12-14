#include "AptValueGC.h"
#include "AptValueNoGC.h"

bool AptValueGC::IsGarbageCollected() const
{
    return true;
}

bool AptValueNoGC::IsGarbageCollected() const
{
    return false;
}

void AptValueNoGC::RegisterReferences() const
{
}
