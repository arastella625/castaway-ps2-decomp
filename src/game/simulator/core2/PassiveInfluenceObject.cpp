#include "game/simulator/core2/PassiveInfluenceObject.h"

cXObject *PassiveInfluenceObject::GetObject()
{
    return mObject;
}

int PassiveInfluenceObject::GetType()
{
    return 1;
}

PassiveInfluenceTileVector *PassiveInfluenceObject::GetTileVector()
{
    return &mTileVector;
}

// Frees the tiles by swapping them into an empty vector, EASTL's way of releasing the memory.
// NON_MATCHING: 23 of 65 words (dr.ps1). The game keeps the high half of PassiveInfluenceItem's
// vtable in s3 from the start and uses it on both paths, and loads the swap's three words into
// other registers. The same swap idiom is what keeps ERDataset::Deallocate parked. Tried only
// this spelling: the temporary form is a parse error with the typedef.
#ifdef NON_MATCHING
PassiveInfluenceObject::~PassiveInfluenceObject()
{
    PassiveInfluenceTileVector empty = PassiveInfluenceTileVector(eastl::allocator());
    empty.swap(mTileVector);
}
#endif

PassiveInfluenceObject::~PassiveInfluenceObject()
{
    do {
        PassiveInfluenceTileVector empty = PassiveInfluenceTileVector(eastl::allocator());
        empty.swap(mTileVector);
    } while (0);
}
