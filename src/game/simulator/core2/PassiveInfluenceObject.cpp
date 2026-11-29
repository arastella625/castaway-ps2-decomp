#include "game/simulator/core2/PassiveInfluenceObject.h"

u32 PassiveInfluenceObject::GetObject()
{
    return field_0x4;
}

int PassiveInfluenceObject::GetType()
{
    return 1;
}

PassiveInfluenceTileVector *PassiveInfluenceObject::GetTileVector()
{
    return &mTileVector;
}
