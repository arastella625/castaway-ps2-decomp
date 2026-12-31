#include "game/cas/CasSceneInGame.h"
#include "game/cas/CasSceneInline.h"
#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "engine/core/EEngine.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/manager/EModelManager.h"
#include "game/UIDB.h"
#include "game/level/ELevelManager.h"
#include "game/level/ERLevel.h"
#include "game/level/LightingEntry.h"
#include "game/simulator/core/Lot.h"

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

void CasSceneInGame::SetMirrorProjectionParams(f32 fieldOfView, f32 nearPlane, f32 farPlane)
{
    if (mMirror)
        mMirror->SetProjectionParams(fieldOfView, nearPlane, farPlane);
}

// Loads the hut again: its level with the light of the time the game stands at, and the mirror.
void CasSceneInGame::Reload()
{
    mFieldOfView = 45.0f;
    mNearPlane = 0.1f;
    mFarPlane = 50.0f;
    mAdvanceTime = false;
    mTime.SetTime(GameTime::GameStartYear, GameTime::GameStartMonth, GameTime::GameStartDay,
        GameTime::GameStartHour, GameTime::GameStartMinute, GameTime::GameStartSecond);
    RELEASE_RESOURCE(mLevel);
    RELEASE_RESOURCE(field_0xb0);
    delete mMirror;
    mMirror = 0;
    EResource *dataset = 0;
    if (_datasetman.IsValid(GetRoomModelId()))
        dataset = _datasetman.EResourceManager::AddRef(GetRoomModelId(), 0, 0);
    u32 id = GetRoomModelId();
    mLevel = (ERLevel *)_levelman.AddRef(id, 0, 0);
    if (mLevel) {
        _pEngine->mCurrentLevel = mLevel;
        mLevel->SetDayNightLightTable(_globals.GetDefaultLightingSequence());
        mLevel->SetSunYawOffset(0.0f);
        mLevel->SetRoomCount(1);
        mTime = UIDB::UIDBGetInt("CAS_CurrentGameTime");
        Level::CreatedLightingEntry entry;
        mLevel->OutsideLightsInit(mTime.GetTimeInHours(), entry);
        mLevel->ResetLightLocations();
        mLevel->InitializeLightingGrid();
        if (!mLevel->MidLotInitDone())
            mLevel->CreateMidLotObjects();
    }
    field_0xb0 = _modelman.AddRef(0x92177793, 0, 0);
    EVec3 corners[4];
    EVec3 moved[4];
    if (GetMirrorCorners(corners)) {
        mMirror = new EMirrorPortal;
        mMirror->SetNumCorners(4);
        mMirror->SetMirrorShader(0xAB5FDCCC);
        SetMirrorProjectionParams(45.0f, 0.0f, 5.0f);
        EVec3 a = corners[1] - corners[0];
        EVec3 b = corners[2] - corners[0];
        EVec3 normal;
        Vec3CrossProduct(a, b, normal);
        Normalize(normal);
        for (int i = 0; i < 4; i++) {
            moved[i] = corners[i] + normal * 0.006f;
            mMirror->SetCorner(i, moved[i]);
        }
    }
    if (dataset)
        _datasetman.DelRef(dataset, 0);
}
