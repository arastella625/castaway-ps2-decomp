#include "game/EHouse.h"
#include "common/EGlobal.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/EIFloor.h"
#include "game/level/EIDirLight.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "weather/WeatherManager.h"

// Part of Wii's g_levelLightingTuning (+0x97 there, a byte). Name ours.
extern bool g_lightGridAllowed; // 0x50BAE4

// Wii: Level::LightingEntry, one row of a lighting sequence. The names of the first and the last
// four colours are ours: only UpdateRoomAmbient's has a use here.
struct Level::LightingEntry {
    u32 pad_0x0;
    EVec3 *mColor0;           // 0x04
    u32 pad_0x8[2];
    EVec3 *mAmbientColor;     // 0x10
    f32 mAmbientIntensity;    // 0x14
    u32 pad_0x18[3];
    EVec3 *mColor1;           // 0x24
    u32 pad_0x28[3];
    EVec3 *mColor2;           // 0x34
    u32 pad_0x38;
    EVec3 *mColor3;           // 0x3c
    u32 pad_0x40;
    EVec3 *mColor4;           // 0x44
    u32 pad_0x48;
    int field_0x4c;           // 0x4c

    LightingEntry(EVec3 *color0, EVec3 *color1, EVec3 *color2, EVec3 *ambientColor,
                  EVec3 *color3, EVec3 *color4)
    {
        mColor0 = color0;
        mColor1 = color1;
        mColor2 = color2;
        mAmbientColor = ambientColor;
        mColor3 = color3;
        mColor4 = color4;
        field_0x4c = 0;
    }
};

// Wii: Level::CreatedLightingEntry, a row with room for its own colours.
struct CreatedLightingEntry : public Level::LightingEntry {
    EVec3 mOwnColor0;       // 0x50
    EVec3 mOwnColor1;       // 0x5c
    EVec3 mOwnAmbientColor; // 0x68
    EVec3 mOwnColor3;       // 0x74
    EVec3 mOwnColor4;       // 0x80
    EVec3 mOwnColor2;       // 0x8c

    // The order of the arguments is what the machine code shows.
    CreatedLightingEntry()
        : LightingEntry(&mOwnColor0, &mOwnColor1, &mOwnColor2, &mOwnAmbientColor, &mOwnColor3, &mOwnColor4)
    {
    }
};

// The game has this out of line too (EHouse.cpp), but InitRoomLighting contains it.
inline void EHouse::UpdateRoomAmbient(const Level::LightingEntry &entry) const
{
    for (int i = 1; i < mNumRoomLights; i++) {
        EILight *light = mRoomLights[i];
        if (light) {
            light->SetIntensity(entry.mAmbientIntensity
                * GetRoomManager()->GetRoom(i)->GetAmbientLightMultiplier());
            light->SetColor(*entry.mAmbientColor);
        }
    }
}

// Passes on what the rooms' own scripts changed: a room's group holds the scale of its lights.
void EHouse::UpdateRoomLights()
{
    if (mLevel->field_0x2ad10)
        mLevel->field_0x2ad10 = !g_lightGridAllowed;
    RoomManager *manager = GetRoomManager();
    const RoomMap &rooms = manager->mRooms;
    for (RoomMapConstIterator it = rooms.begin(); it != rooms.end(); ++it) {
        Room *room = RoomManager::GetRoom(it);
        if (room) {
            room->field_0x50 = mLevel->GetPointLightDimmer();
            Room *group = manager->GetRoom(room->field_0xa);
            if (room->mUsed && group && group->mIntensityScaled) {
                if (group->GetRoomID() == 0) {
                    mLevel->GetSun()->SetIntensityScale(group->mIntensityScale);
                    mLevel->GetMoon()->SetIntensityScale(group->mIntensityScale);
                }
                mLevel->UpdateLightsIntensityScale(group->GetRoomID(), group->mIntensityScale);
                group->mIntensityScaled = false;
            }
        }
    }
}

// Wii's name: where an instance is, for the light of a room.
void LightLocation(u32 data, bool other, s16 &room, s16 &group); // 0x347980

// One ambient light for each lighting group, and then the time of day's colours.
void EHouse::InitRoomLighting()
{
    CleanUpRoomLights();
    field_0x10 = true;
    mRoomLights = new EILight *[mNumRoomLights];
    RoomManager *manager = GetRoomManager();
    for (int i = 0; i < mNumRoomLights; i++) {
        if (manager->GetRoom(i)->field_0xa) {
            EILight *light = new EIAmbLight;
            light->Init();
            mRoomLights[i] = light;
            light->RegisterThisSideFn(i, LightLocation);
            mLevel->InsertLight(light);
        } else {
            mRoomLights[i] = 0;
        }
    }
    CreatedLightingEntry entry;
    if (mLevel)
        mLevel->OutsideLightsInit(mHour, entry);
    UpdateRoomAmbient(entry);
    if (mLevel) {
        mLevel->ResetLightLocations();
        mLevel->InitializeLightingGrid();
    }
}

// The out-of-line copy, which only this function calls.
void CallUpdateRoomAmbient(const EHouse *house, const Level::LightingEntry &entry)
    __asm__("UpdateRoomAmbient__C6EHouseRCQ25Level13LightingEntry");

void EHouse::Update()
{
    EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    if (controller->GetBtnResult(controller->GetBtnPressedMask(0), false, 0x200))
        Refresh();
    if (EIFloor::m_bRebuildFloors) {
        EIFloor::DestroyFloors();
        EIFloor::CreateFloors(_globals.mHouse);
        EIFloor::m_bRebuildFloors = false;
    }
    field_0xc = 1;
    WeatherManager *weather = GetWeatherManager();
    cSimulator *simulator = GetSimulator();
    mHour = simulator->GetGlobal(0) + simulator->GetGlobal(5) * (1.0f / 60.0f)
        + simulator->GetGlobal(6) * (1.0f / 3600.0f);
    weather->Update(simulator->GetCurrentGameTime());
    CreatedLightingEntry entry;
    if (mLevel)
        mLevel->OutsideLightsUpdate(mHour, entry, true);
    CallUpdateRoomAmbient(this, entry);
    UpdateRoomLights();
    if (mLevel)
        mLevel->Update();
    field_0xc = 0;
}
