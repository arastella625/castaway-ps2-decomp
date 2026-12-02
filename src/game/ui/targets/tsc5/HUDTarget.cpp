#include "game/GameData.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"

void HUDTarget::SetVariable(const char *name, const char *value)
{
    SetPlayerVariable(name, value);
}

int HUDTarget::GetVariable(const char *name)
{
    return GetPlayerVariable(name);
}

int HUDTarget::GetLocalizable(const char *name)
{
    return GetPlayerLocalizable(name);
}

// The HUD's filter on the player's controller, at priority 100, holds commands 0x27 and 0x28.
void HUDTarget::AttachControllers()
{
    EController *controller = _pCtrlMan->GetPlayerController();
    mButtonFilter = controller->AddFilter(0, "HUDTarget::AttachControllers", 100);
    controller->AddCmdToFilter(mButtonFilter, 0x27);
    controller->AddCmdToFilter(mButtonFilter, 0x28);
}

void HUDTarget::ReleaseControllers()
{
    if (mButtonFilter != 0) {
        _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex())->RemoveFilter(mButtonFilter);
        mButtonFilter = 0;
    }
}
