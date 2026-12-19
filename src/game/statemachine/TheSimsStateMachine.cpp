#include "game/statemachine/TheSimsStateMachine.h"
#include "game/GameData.h"
#include "game/statemachine/UIObjectBase.h"

// StateMachine::Shutdown inlined, then the main menu's UI goes.
void TheSimsStateMachine::Shutdown()
{
    mStatus.ShutdownCurState();
    delete _gd.mMainMenuUI;
    _gd.mMainMenuUI = 0;
}

// The states run only on the frames GameData lets through.
void TheSimsStateMachine::Update(float seconds)
{
    if (_gd.SystemPreUpdate())
        StateMachine::Update(seconds);
}

// StateMachine::Draw inlined. mDrawTopmost says whether this frame's states drew, for
// StateMachine::DrawTopmost.
void TheSimsStateMachine::Draw(ERC *erc)
{
    if (_gd.SystemPreDraw(erc)) {
        _gd.mDrawTopmost = 1;
        if (IsEnabled())
            mStatus.DrawCurState(erc);
    } else {
        _gd.mDrawTopmost = 0;
    }
    _gd.SystemPostDraw(erc);
}
