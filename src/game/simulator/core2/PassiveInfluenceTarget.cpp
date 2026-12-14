#include "game/simulator/core2/PassiveInfluenceTarget.h"

cXObject *PassiveInfluenceTarget::GetObject()
{
    return mObject;
}

int PassiveInfluenceTarget::GetType()
{
    return 2;
}

PassiveInfluenceTileVector *PassiveInfluenceTarget::GetTileVector()
{
    return &mTileVector;
}
