#include "game/ui/targets/tsc5/LoadGameTarget.h"
#include "engine/core/Background.h"
#include "game/BG.h"

void LoadGameTarget::BGCall_PerformLoad()
{
    BG::s_bBGComplete = false;
    _pBackground->ExecuteArgRoutine(BGExec_PerformLoad, this);
}

// Runs on the background thread.
void LoadGameTarget::BGExec_PerformLoad(void *target)
{
    LoadGameTarget *self = (LoadGameTarget *)target;
    if (self)
        self->PerformLoad();
    BG::End();
}
