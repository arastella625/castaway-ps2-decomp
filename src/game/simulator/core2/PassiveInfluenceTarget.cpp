#include "game/simulator/core2/PassiveInfluenceTarget.h"

u32 PassiveInfluenceTarget::GetObject()
{
    return field_0x4;
}

int PassiveInfluenceTarget::GetType()
{
    return 2;
}

PassiveInfluenceTileVector *PassiveInfluenceTarget::GetTileVector()
{
    return &mTileVector;
}
