#include "game/ui/targets/tsc6/EndGameCreditsManager.h"
#include "game/GameData.h"
#include "game/ui/targets/s2c/H2DTarget.h"

int EndGameCreditsManager::GetVariable(const char *a)
{
    return 0;
}

// Releases one HUD pause, if there is a HUD, as Wii does.
EndGameCreditsManager::~EndGameCreditsManager()
{
    if (_gd.mHud)
        H2DTarget::ReleasePause(false);
    UIObjectBaseClean();
}
