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
