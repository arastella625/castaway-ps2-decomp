#include "game/simulator/core2/PassiveInfluenceMovable.h"

cXObject *PassiveInfluenceMovable::GetObject()
{
    return mObject;
}

int PassiveInfluenceMovable::GetType()
{
    return 3;
}

PassiveInfluenceTileVector *PassiveInfluenceMovable::GetTileVector()
{
    return &m_TileVector;
}

PassiveInfluenceMovable::~PassiveInfluenceMovable()
{
    do {
        PassiveInfluenceTileVector empty = PassiveInfluenceTileVector(eastl::allocator());
        empty.swap(m_TileVector);
    } while (0);
    do {
        typedef eastl::vector<TypedMotiveInc, eastl::allocator> Motives;
        Motives empty = Motives(eastl::allocator());
        empty.swap(mMotives);
    } while (0);
}
