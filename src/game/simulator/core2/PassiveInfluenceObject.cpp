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

PassiveInfluenceObject::~PassiveInfluenceObject()
{
    do {
        PassiveInfluenceTileVector empty = PassiveInfluenceTileVector(eastl::allocator());
        empty.swap(mTileVector);
    } while (0);
}
