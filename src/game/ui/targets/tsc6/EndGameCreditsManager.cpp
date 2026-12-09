#include "game/ui/targets/tsc6/EndGameCreditsManager.h"
#include "game/GameData.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/s2c/CRDTarget.h"
#include "game/level/SequenceManager.h"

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

// The credits screen says "CRD_Completed" to its owner once it has faded out.
void EndGameCreditsManager::SetVariable(const char *name, const char *value)
{
    if (varcmp("CRD_Completed", name) && mCredits) {
        mCredits->HideCredits();
        delete mCredits;
        mCredits = 0;
        SequenceManager::GetSingleton()->EndCredits();
    }
}
