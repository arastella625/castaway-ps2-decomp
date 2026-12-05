#include "game/interactor/DirectInteractor.h"
#include "game/GameData.h"

// Autonomy takes over the Sim, so the HUD's open menu closes.
void InteractorModule::DirectInteractor::SetAutonomous()
{
    mAutonomous = 1;
    if (_gd.mHudTarget)
        _gd.mHudTarget->CloseMenu(false);
}
