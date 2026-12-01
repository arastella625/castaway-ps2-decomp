#include "game/statemachine/TheSimsSimsIntroMovieState.h"
#include "game/GameData.h"
#include "common/EGlobal.h"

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
