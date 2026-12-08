#include "game/cas/CasSceneDefault.h"

const char *CasSceneDefault::GetSceneName() const
{
    return "default";
}

u32 CasSceneDefault::GetRoomModelId() const
{
    return CAS_DEFAULT_ROOM_ID;
}

int CasSceneDefault::GetRoomID() const
{
    return 0;
}

const char *CasSceneDefault::GetAmbientScoreName() const
{
    return "scoreCAS";
}
