#include "game/simulator/core2/PassiveInfluencePortal.h"

cXObject *PassiveInfluencePortal::GetObject()
{
    return mObject;
}

int PassiveInfluencePortal::GetType()
{
    return 4;
}

PassiveInfluenceTileVector *PassiveInfluencePortal::GetTileVector()
{
    return &m_TileVector;
}

PassiveInfluencePortal::~PassiveInfluencePortal()
{
    do {
        PassiveInfluenceTileVector empty = PassiveInfluenceTileVector(eastl::allocator());
        empty.swap(m_TileVector);
    } while (0);
    mApplied.clear();
}
