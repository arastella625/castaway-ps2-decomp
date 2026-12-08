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
