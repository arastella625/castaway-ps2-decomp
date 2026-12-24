#include "game/simulator/core2/PassiveInfluencePerson.h"

cXObject *PassiveInfluencePerson::GetObject()
{
    return mObject;
}

// 0, where the other kinds return 1 to 4.
int PassiveInfluencePerson::GetType()
{
    return 0;
}

PassiveInfluenceTileVector *PassiveInfluencePerson::GetTileVector()
{
    return &mTileVector;
}

PassiveInfluencePerson::~PassiveInfluencePerson()
{
    do {
        PassiveInfluenceTileVector empty = PassiveInfluenceTileVector(eastl::allocator());
        empty.swap(mTileVector);
    } while (0);
    do {
        typedef eastl::vector<TypedMotiveInc, eastl::allocator> Motives;
        Motives empty = Motives(eastl::allocator());
        empty.swap(mMotives);
    } while (0);
}
