#include "game/simulator/core2/PassiveInfluencePortal.h"

u32 PassiveInfluencePortal::GetObject()
{
    return field_0x4;
}

int PassiveInfluencePortal::GetType()
{
    return 4;
}

PassiveInfluenceTileVector *PassiveInfluencePortal::GetTileVector()
{
    return &m_TileVector;
}
