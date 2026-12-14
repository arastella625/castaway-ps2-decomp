#include "game/statemachine/TheSimsSimsIntroMovieState.h"
#include "game/GameData.h"
#include "common/EGlobal.h"
#include "engine/core/EAudio.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/ESimsApp.h"

TheSimsSimsIntroMovieState::~TheSimsSimsIntroMovieState()
{
}

void TheSimsSimsIntroMovieState::Startup()
{
    OwnerSetNextState(7, 0.0f);
    field_0x20 = 0;
    _gd.SetBlackGraphicsBackgroundColor();
}

void TheSimsSimsIntroMovieState::Shutdown()
{
    if (mUIDisabled) {
        _globals.SetUIUpdateEnable(1);
        _globals.SetUIDrawEnable(1);
        mUIDisabled = 0;
    }
    _gd.SetUglyGraphicsBackgroundColor();
}

// Wii: StateMachineState::Update first. Any press of command 0x2B skips the movie: the music
// comes back up, and once it is all the way up the movie stops.
void TheSimsSimsIntroMovieState::Update(float seconds)
{
    if (_pCtrlMan->GetController(0)->GetCmdPressed(0x2b, 0xffffffff))
        field_0x20 = 1;
    if (field_0x20) {
        if (_pActualAudio->AdjustMusicVolume(0.05f))
            _app.StopMovie();
    }
    if (!_app.IsMovieStarting() && !_app.IsMoviePlaying())
        OwnerSetNextState(7, 0.0f);
}
