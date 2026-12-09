#include "game/statemachine/TheSimsEAMovieState.h"
#include "game/GameData.h"
#include "common/EGlobal.h"
#include "engine/core/EAudio.h"

TheSimsEAMovieState::~TheSimsEAMovieState()
{
}

void TheSimsEAMovieState::Draw(ERC *erc)
{
}

void TheSimsEAMovieState::Update(float seconds)
{
    if (_gd.mEALTarget->IsDone())
        OwnerSetNextState(5, 0.0f);
}

void TheSimsEAMovieState::Shutdown()
{
    if (mUIDisabled) {
        _globals.SetUIUpdateEnable(1);
        _globals.SetUIDrawEnable(1);
        mUIDisabled = 0;
    }
    delete _gd.mEALTarget;
    _gd.mEALTarget = 0;
    _gd.SetUglyGraphicsBackgroundColor();
}

// Wii: StateMachineState::Startup and TRCStateMachine::Monitor(false, 0) first; PS2 has
// neither.
void TheSimsEAMovieState::Startup()
{
    _pActualAudio->SetMusicVolume(1.0f);
    if (_globals.mSkipStartupMovies || _globals.mSkipMaxisLogo) {
        OwnerSetNextState(5, 0.0f);
    } else {
        _globals.SetUIUpdateEnable(1);
        _globals.SetUIDrawEnable(1);
        mUIDisabled = 0;
        if (!_gd.mEALTarget)
            _gd.mEALTarget = new EALTarget;
    }
    _gd.SetBlackGraphicsBackgroundColor();
}
