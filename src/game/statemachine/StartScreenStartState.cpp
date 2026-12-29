#include "game/statemachine/StartScreenStartState.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/statemachine/TheSimsStartScreenStateMachine.h"
#include "engine/manager/EShaderManager.h"
#include "common/HDDThread.h"
#include "engine/core/EAudio.h"
#include "engine/core/EClockMan.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/ui/core/OptionsRecon.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/GameData.h"

// The start screen's background shader. Name ours.
static const u32 kStartScreenShader = 0x7F5ABC2D;

// Wii: StateMachineState::Startup and TRCStateMachine::Monitor(true, 0) first; PS2 has
// neither.
void StartScreenStartState::Startup()
{
    g_hddThread.SetPriorityHigh();
    s_pVars->mTime = 0.0f;
    s_pVars->mBlinkOn = 1;
    s_pVars->mBlinkTime = 0.0f;
    s_pVars->field_0x2c = 1;
    if (s_pVars->field_0x34 == 0.0f)
        _gd.CopyrightFadeIn();
    mBackground = (ERShader *)_shaderman.AddRefAsync(kStartScreenShader);
    mLogo = (ERShader *)_shaderman.AddRefAsync(_gd.GetLocalizedSims2Logo());
}

// Wii: StateMachineState::Shutdown first.
void StartScreenStartState::Shutdown()
{
    _shaderman.DelRefAsync(kStartScreenShader, 1);
    mBackground = 0;
    _shaderman.DelRefAsync(_gd.GetLocalizedSims2Logo(), 1);
    mLogo = 0;
}

inline f32 QTimer::RealTime()
{
    return _pClockMan->GetSec(&_sysclock);
}

inline bool GameData::CopyrightUpLongEnough()
{
    return QTimer::RealTime() - mCopyrightTimer.mStart > 5.0f;
}

// Start pressed four seconds in or later starts the menu's load; while it runs the copyright
// line fades out, and the next state waits for the iris. Wii also calls the base's Update.
void StartScreenStartState::Update(float seconds)
{
    if (!mBackground)
        mBackground = (ERShader *)_shaderman.GetRef(kStartScreenShader);
    if (!mLogo)
        mLogo = (ERShader *)_shaderman.GetRef(_gd.GetLocalizedSims2Logo());
    if (LoadingScreenStateMachine::LoadInProgress()) {
        if (_gd.CopyrightIsFadedIn() && !_gd.CopyrightIsFadedOut() && !_gd.CopyrightIsFadeOut()
            && _gd.CopyrightUpLongEnough())
            _gd.CopyrightFadeOut();
        if (LoadingScreenStateMachine::IsFadedIn())
            GetStateMachine()->OwnerSetNextState(8, 0.0f);
        return;
    }
    s_pVars->field_0x34 += _dt;
    if (_pCtrlMan->GetController(0)->GetCmdPressed(0x2b, 0xffffffff) && s_pVars->field_0x34 >= 4.0f)
        StateMachineFlow::SetFlowRequest((eGameState)1);
    if (StateMachineFlow::IsFlowRequestPending() && StateMachineFlow::GetFlowRequest() == 1) {
        StateMachineFlow::AcceptFlowRequest();
        UIAUDIO::Instance()->PlaySound(0x374BDCEA);
        _pActualAudio->PlayMusic(EPMDesc("music_menu_theme_loop", true));
        _pActualAudio->SetMusicVolume(_globals.mOptionsRecon->GetMusicVolume() * 0.05f);
        LoadingScreenStateMachine::StartingLoadInline((CLoadingScreen::eLoadingScreenMode)0);
    }
}

void StartScreenStartState::Draw(ERC *erc)
{
    if (mBackground) {
        mBackground->Select(erc, 0);
        erc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                  EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
    }
    if (mLogo) {
        mLogo->Select(erc, 0);
        erc->Rect(EVec2(0.19999999f, 0.23571426f), EVec2(0.8f, 0.6642857f), EVec2(0.0f, 1.0f),
                  EVec2(1.0f, 0.0f), EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
    }
    if (s_pVars->field_0x34 >= 4.0f) {
        s_pVars->field_0x34 = 4.0f;
        s_pVars->DrawPressStart(erc);
    }
}
