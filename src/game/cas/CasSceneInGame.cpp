#include "game/cas/CasSceneInGame.h"
#include "game/cas/CasSceneInline.h"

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

CasSceneInGame::CasSceneInGame() : field_0xb0(0), mMirror(0)
{
}

CasSceneInGame::~CasSceneInGame()
{
    GetWeatherManager()->SetForceRain(false);
    RELEASE_RESOURCE(field_0xb0);
    delete mMirror;
    mMirror = 0;
}

void CasSceneInGame::DoFirstUpdate()
{
    WeatherManager *weather = GetWeatherManager();
    weather->Resume(mTime);
    weather->SetForceRain(true);
}

int CasSceneInGame::GetMirrorCorners(EVec3 *corners) const
{
    void *to = corners;
    if (!to)
        return 0;
    const void *from = kMirrorClothingCorners;
    memcpy(to, from, sizeof(kMirrorClothingCorners));
    return 1;
}

void CasSceneInGame::DrawRoom(ERC *erc, const EMat4 &orient)
{
    CAS_SCENE_DRAW_ROOM(erc, orient)
}
