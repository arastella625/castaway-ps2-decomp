#include "game/statemachine/UrbzModeNewGameState.h"
#include "common/EGlobal.h"
#include "game/ui/core/OptionsRecon.h"

void UrbzModeNewGameState::Reset()
{
    SetStage(0);
    _globals.mOptionsRecon->ResetToDefaults();
    _globals.mTransitionType = 5;
}
