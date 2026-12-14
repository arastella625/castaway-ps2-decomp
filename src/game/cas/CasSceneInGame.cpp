#include "game/cas/CasSceneInGame.h"

const char *CasSceneInGame::GetSceneName() const
{
    return "ingame";
}

u32 CasSceneInGame::GetRoomModelId() const
{
    return CAS_INGAME_ROOM_ID;
}

int CasSceneInGame::GetRoomID() const
{
    return 1;
}

const char *CasSceneInGame::GetAmbientScoreName() const
{
    return "scoreCAS";
}
