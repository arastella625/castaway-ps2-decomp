#include "game/ui/targets/tsc6/HUTIO.h"
#include "game/EMemoryMeterWin.h"
#include "game/GameData.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"

// The object memory meter doesn't look while the object goes.
void HUTIO::DeleteHutPlacementObject()
{
    if (mPlacementObject) {
        GetMemoryMeterWin(&_gd)->SkipPollMemoryLevels(true);
        GetObjectModule()->KillObject(mPlacementObject->GetID());
        mPlacementObject = 0;
        GetMemoryMeterWin(&_gd)->SkipPollMemoryLevels(false);
    }
}
