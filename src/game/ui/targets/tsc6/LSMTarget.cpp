#include "game/ui/targets/tsc6/LSMTarget.h"
#include "common/EGlobal.h"

// Lots count from 0, houses from 1.
const u16 *LSMTarget::GetLotName(int lot)
{
    const char *house = GetHouseNameText(lot + 1);
    ELocString name = _globals.HouseNameText(house);
    return name;
}
