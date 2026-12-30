// Functions the other Apt files inline and the game also has out of line. An inline function's
// own copy goes to a link-once section, which the verifier doesn't read, so these are written
// out here.
#define APT_DEFINES_INLINE_COPIES
#define EASTRINGC_DEFER_INLINES
#define APTFILE_DEFER_INLINES
#include "AptCharacterInst.h"
#include "AptNativeHash.h"
#include "AptFile.h"

extern "C" void *memset(void *to, int value, unsigned int size);

void AptCharacterInst::PreDestroy()
{
}

AptCharacterInst::~AptCharacterInst()
{
    delete mNativeHash;
}

AptCharacter *AptFile::GetMainCharacter() const
{
    return mMovie;
}

void AptFile::operator delete(void *block, unsigned int size)
{
    gpNonGCPoolManager->Deallocate(block, size);
}

void AptNativeHash::FirstAllocation()
{
    mTable = (AptHashItem *)gpNonGCPoolManager->Allocate(mTableSize * 8);
    memset(mTable, 0, mTableSize * 8);
}
