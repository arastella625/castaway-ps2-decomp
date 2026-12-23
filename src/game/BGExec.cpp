#include "game/BG.h"
#include "common/EGlobal.h"
#include "engine/resource/EResourceLoader.h"
#include "game/EHouse.h"
#include "game/GameData.h"

// BGExec_LoadHouse (0x3512F0) is not here: Neighborhood::LoadHouse (0x205D20), which it calls, takes a
// Globs::TransitionType, and Neighborhood.h declares Globs after Neighborhood.
void BGExec_LoadDefaultNeighborhood()
{
    _gd.LoadDefaultNeighborhood();
    BG::End();
}

void BGExec_CurHouseInit()
{
    _globals.mHouse->Init();
    BG::End();
}

void BGExec_FlushResQueue()
{
    _pResLoader->FlushCommandQueue();
    BG::End();
}

// A transition type outside 1 to 6 becomes 3.
void BGExec_SetCurHouse()
{
    if (_globals.mTransitionType < 1 || _globals.mTransitionType > 6)
        _globals.mTransitionType = 3;
    _globals.SetCurHouse(_globals.mTransitionLot);
    BG::End();
}
