#include "game/ui/targets/tsc6/LSMTarget.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/simulator/core/Interaction.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"

// The game's copy is CELTarget's and TIRTarget's (0x4D4990); see TIRTarget.cpp.
static const char sLoaded[] = "loaded";

// LSM_exists tells the movie the target is loaded, with a sound.
int LSMTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("LSM_exists", name)) {
        UIAUDIO::Instance()->PlaySound(0xFEF93D04);
        strcpy(value, sLoaded);
    }
    strlen(value);
    return (int)value;
}

// The name of the lot under the cursor and the travel time to it.
// Puts the cursor back in the middle of the screen and frees the lot data.
LSMTarget::~LSMTarget()
{
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "NGHTarget::~NGHTarget");
    CURTarget::Instance()->SetPosition(0x140, 0xe0);
    for (int i = 0; i < 27; i++)
        delete mLotData[i];
    _globals.mAptViewer->PopAptButtonFilter(mFilter);
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4f);
    UIObjectBaseClean();
}

int LSMTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (UIObjectBase::varcmp("LSM_island_name", name)) {
        if (IsValidLot(mLot))
            ewcscpy(text, GetLotName(mLot));
    } else if (UIObjectBase::varcmp("LSM_travel_time", name)) {
        if (IsValidLot(mLot)) {
            BString2 message;
            MakeTravelTimeMsg(message);
            ewcscpy(text, message.c_str());
        }
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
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
