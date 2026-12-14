#include "game/ui/targets/s2c/PCTTarget.h"
#include "engine/utility/EController.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/s2c/BBHTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

void PCTTarget::ZeroInputCallback()
{
    field_0xfc = 0;
}

void PCTTarget::DialogClosedCallback()
{
    field_0xfc = 0;
}

// Leaves build/buy: back to the island (flow state 0x1A), or only closes the dialog when one is
// up. Wii calls BBHTarget::HideBuildBuyHUD and set_dialog_visible; PS2 has both inline.
bool PCTTarget::exit_build_buy()
{
    UISimulatorSupport::ClearActionMenu();
    field_0xa0 = true;
    UISimulatorSupport::set_interactor_to_null();
    mBBH->HideBuildBuyHUDInline();
    if (field_0xf8)
        set_dialog_visible_hidden(false);
    else
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1a);
    return true;
}

// Opens the build/buy store screen (0x30) with the HUD hidden and the cursor taken away.
bool PCTTarget::launch_bbs()
{
    UISimulatorSupport::ClearActionMenu();
    mBBH->HideBuildBuyHUDInline();
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "BBS");
    mBBSFilter = pushAptButtonFilterALL("BBS");
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x30);
    return true;
}

// Flash may talk to the build/buy screens once neither screen 0x47 nor 0x2E is up.
bool PCTTarget::FlashScreenReady()
{
    UIScreenManager *screens = _globals.mScreenManager;
    if (screens->IsScreenManaged((UIScreenID)0x47))
        return false;
    return screens->IsScreenManaged((UIScreenID)0x2e) == false;
}
// Button 7 leaves build/buy unless the interactor is busy; then the HUD's funds and the fire
// warnings.
void PCTTarget::Update()
{
    switch (get_interactor_state()) {
    case 2:
    case 4:
    case 6:
    case 8:
        break;
    default:
        if (mController->GetCmdDown(7, mFilter)) {
            UISimulatorSupport::play_sound(0x48ae94f);
            exit_build_buy();
        }
        break;
    }
    if (mBBH && mBBH->IsBuildBuyHUDActiveInline())
        mBBH->UpdateBuildBuyHUDInline();
    mFireMarshall.LaunchWarnings();
}
