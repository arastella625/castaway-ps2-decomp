#include "game/ui/targets/tsc5/KNLTarget.h"

int KNLTarget::PetPointsToSpend()
{
    return mDays * m_sCostPerKennelDay;
}
