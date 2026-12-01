#include "game/ui/targets/tsc5/PPCTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

int PPCTarget::SimoleonsToConvert()
{
    return mPetPoints * UISimulatorSupport::GetSimoleonsPerPetPoint();
}
