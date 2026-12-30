#include "game/ui/targets/tsc6/EndGameCreditsManager.h"
#include "game/GameData.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/s2c/CRDTarget.h"
#include "game/level/SequenceManager.h"
#include "game/simulator/core/Lot.h"

int EndGameCreditsManager::GetVariable(const char *a)
{
    return 0;
}

EndGameCreditsManager::EndGameCreditsManager()
    : mCredits(0)
{
    UI_OBJECT_FUNCTORS(EndGameCreditsManager);
    mBankName = "EndGameCreditsManager";
    UIObjectBaseInit();
    if (_gd.mHud)
        H2DTarget::IncPause(false);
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

void EndGameCreditsManager::StartCredits()
{
    if (!mCredits) {
        if (_gd.mHudTarget) {
            delete _gd.mHudTarget;
            _gd.mHudTarget = 0;
            GetSimulator()->Pause();
        }
        mCredits = new CRDTarget(this);
        mCredits->ShowCredits();
    }
}
