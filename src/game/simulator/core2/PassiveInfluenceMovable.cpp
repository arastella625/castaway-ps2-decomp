#include "game/simulator/core2/PassiveInfluenceMovable.h"

u32 PassiveInfluenceMovable::GetObject()
{
    return field_0x4;
}

int PassiveInfluenceMovable::GetType()
{
    return 3;
}

PassiveInfluenceTileVector *PassiveInfluenceMovable::GetTileVector()
{
    return &m_TileVector;
}
