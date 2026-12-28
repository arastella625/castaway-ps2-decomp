#include "game/BG.h"
#include "common/EGlobal.h"
#include "engine/core/Background.h"
#include "engine/resource/EResourceLoader.h"
#include "game/EHouse.h"
#include "game/GameData.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/SoundPlayer.h"

// Each BGCall marks the job unfinished and hands its BGExec to the background thread.
void BGCall_LoadDefaultNeighborhood()
{
    BG::Start();
    _pBackground->ExecuteRoutine(BGExec_LoadDefaultNeighborhood);
}

void BGCall_LoadHouse()
{
    BG::Start();
    _pBackground->ExecuteRoutine(BGExec_LoadHouse);
}

void BGCall_CurHouseInit()
{
    BG::Start();
    _pBackground->ExecuteRoutine(BGExec_CurHouseInit);
}

void BGCall_FlushResQueue()
{
    BG::Start();
    _pBackground->ExecuteRoutine(BGExec_FlushResQueue);
}

void BGCall_SetCurHouse()
{
    BG::Start();
    _pBackground->ExecuteRoutine(BGExec_SetCurHouse);
}

void BGCall_CASTargetInit(bool skipUI)
{
    BG::Start();
    s_casTargetSkipUI = skipUI;
    _pBackground->ExecuteRoutine(BGExec_CASTargetInit);
}

// Runs at once, on the caller's thread.
void BGCall_SetGameModeAndResumeSounds()
{
    GetSoundPlayer()->SetGameMode(1);
    GetSoundPlayer()->ResumeSounds();
}
