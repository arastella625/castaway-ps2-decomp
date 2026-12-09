#include "game/GameData.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/simulator/core2/cXPerson.h"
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

// Wii's body: the movie's setHUDMode gets the parameter and the mode.
int HUDTarget::RequestHUD(s16 mode, s16 subMode, s16 param)
{
    if (mHUDMode == mode && mHUDSubMode == subMode)
        return 1;
    if (mode)
        mHUDParam = param;
    else
        mHUDParam = 0;
    mHUDMode = mode;
    mHUDSubMode = mHUDMode ? subMode : 0;
    char paramText[16];
    char modeText[16];
    Sprintf(paramText, "%d", mHUDParam);
    Sprintf(modeText, "%d", mHUDMode);
    _gpAptViewer->NewCallFunction("setHUDMode", 0, 0, 2, paramText, modeText);
    return 1;
}

void HUDTarget::OnPlayerHUDShow()
{
    mPlayerHUDState = 2;
    UpdateActivePlayer(true);
}

void HUDTarget::OnPlayerHUDHide()
{
    mPlayerHUDState = 0;
    InstallHUDIcons();
}

void HUDTarget::OnPlayerHUDHideStart()
{
    ActionMenu *menu = mHud->mActionMenu;
    if (menu)
        menu->CloseMenuInline(false);
    if (!ShouldHUDBeVisible())
        UpdateActivePlayer(false);
    mPlayerHUDState = 1;
}

void HUDTarget::OnHUDShow() const
{
}

void HUDTarget::OnHUDHideStart() const
{
}

void HUDTarget::OnHUDHide()
{
}

void HUDTarget::UpdateActivePlayer(bool attach) const
{
    cXPerson *person = _globals.mPlayerPerson;
    if (person)
        person->AttachToHUD(attach);
}

void HUDTarget::NotifyMenuRemoveObj(cXObject *object)
{
    ActionMenu *menu = mHud->mActionMenu;
    if (menu && menu->IsObjectInMenu(object))
        mHud->mActionMenu->CloseMenuInline(false);
}

void HUDTarget::NotifyLotEndOccured()
{
    if (mHud)
        mHud->NotifyLotEndOccured();
}

void HUDTarget::NotifyLotStartOccured()
{
    if (mHud)
        mHud->NotifyLotStartOccured();
}

// The Wii's bodies: IsMenuAvailable's answer is not used.
void HUDTarget::CompleteMenu()
{
    if (mHud->mActionMenu) {
        IsMenuAvailable();
        mHud->mActionMenu->CompleteMenu();
    }
}

int HUDTarget::ShowMenu(bool a)
{
    int shown = 0;
    if (mHud->mActionMenu) {
        IsMenuAvailable();
        shown = mHud->mActionMenu->ShowMenu(a);
    }
    return shown;
}
