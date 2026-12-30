#include "game/statemachine/StartScreenStartState.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/statemachine/TheSimsStartScreenStateMachine.h"
#include "common/EGlobal.h"
#include "engine/core/EAudio.h"
#include "engine/core/EClockMan.h"
#include "engine/manager/EControllerManager.h"
#include "engine/manager/EShaderManager.h"
#include "engine/utility/EController.h"
#include "game/CopyrightTime.h"
#include "game/ui/core/OptionsRecon.h"
#include "game/ui/core/UIAUDIO.h"

extern f32 _dt; // 0x49FDC4

// Wii: StateMachineState::Update first. Start is taken only once field_0x34 has counted to four
// seconds; it plays the menu music and asks for the loading screen.
void StartScreenStartState::Update(float seconds)
{
    if (!mBackground)
        mBackground = _shaderman.GetRef(0x7F5ABC2D);
    if (!mLogo)
        mLogo = _shaderman.GetRef(_gd.GetLocalizedSims2Logo());
    if (LoadingScreenStateMachine::LoadInProgress()) {
        _gd.CopyrightUpdate();
        if (LoadingScreenStateMachine::IsFadedIn())
            GetStateMachine()->OwnerSetNextState(8, 0.0f);
    } else {
        s_pVars->field_0x34 += _dt;
        if (_pCtrlMan->GetController(0)->GetCmdPressed(0x2b, 0xffffffff) && s_pVars->field_0x34 >= 4.0f)
            SetFlowRequest((eGameState)1);
        if (IsFlowRequestPending()) {
            switch (GetFlowRequest()) {
            case 1:
                AcceptFlowRequest();
                UIAUDIO::Instance()->PlaySound(0x374BDCEA);
                _pActualAudio->PlayMusic(EPMDesc("music_menu_theme_loop", true));
                _pActualAudio->SetMusicVolume(_globals.mOptionsRecon->GetMusicVolume() * 0.05f);
                LoadingScreenStateMachine::StartingLoadInline(CLoadingScreen::TO_MAIN);
                break;
            }
        }
    }
}
