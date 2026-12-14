#include "AptValueWithHash.h"

AptNativeHash *AptValueWithHash::GetNativeHashVirtual()
{
    return &mHash;
}

int AptValueWithHash::ContainsNativeHashVirtual() const
{
    return 1;
}

void AptValueWithHash::RegisterReferences() const
{
    mHash.RegisterReferences(this);
}

void AptValueWithHash::DestroyGCPointers()
{
    mHash.DestroyGCPointers();
}
