#include "game/ui/targets/tsc6/LSMTarget.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIAUDIO.h"

// The game's copy is CELTarget's and TIRTarget's (0x4D4990); see TIRTarget.cpp.
static const char sLoaded[] = "loaded";

// LSM_exists tells the movie the target is loaded, with a sound.
char *LSMTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("LSM_exists", name)) {
        UIAUDIO::Instance()->PlaySound(0xFEF93D04);
        strcpy(value, sLoaded);
    }
    strlen(value);
    return value;
}

// The middle of the 640 x 448 stage, and the cursor shown in its normal state.
void LSMTarget::ResetCursor()
{
    SetCursor(0x140, 0xe0);
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "LSMTarget::ResetCursor");
    CURTarget::Instance()->SetCursorState(0);
}

// Lots count from 0, houses from 1.
const u16 *LSMTarget::GetLotName(int lot)
{
    const char *house = GetHouseNameText(lot + 1);
    ELocString name = _globals.HouseNameText(house);
    return name;
}
