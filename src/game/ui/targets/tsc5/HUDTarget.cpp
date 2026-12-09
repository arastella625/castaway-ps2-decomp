#include "game/GameData.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/ActionMenuInline.h"

// Simulator core (Wii: GetJobHUDControlName(short)); the HUD control functions call it and
// drop the result.
const char *GetJobHUDControlName(s16 id); // 0x23D9C0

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

// Wii's bodies: the PS2 keeps only the name lookup, whose result is dropped.
int HUDTarget::AddHUDControl(s16 type, s16 instance, s16 &control) const
{
    control = type;
    GetJobHUDControlName(type);
    return 1;
}

int HUDTarget::RemoveHUDControl(s16 instance, s16 control) const
{
    GetJobHUDControlName(control);
    return 1;
}

void HUDTarget::CloseMenu(bool a)
{
    ActionMenu *menu = mHud->mActionMenu;
    if (menu)
        menu->CloseMenuInline(a);
}
