#include "game/EHouse.h"
#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "game/EIFloor.h"
#include "game/interactor/Interactor.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"

// Wii: Level::LightingEntry, one row of a lighting sequence. Only what UpdateRoomAmbient reads.
struct Level::LightingEntry {
    u8 pad_0x0[0x10];
    const EVec3 *mAmbientColor; // 0x10
    f32 mAmbientIntensity;      // 0x14
};

void SetupInterestFade(); // 0x3176B8, Wii's name

// Walls up and walls cut away take turns. The ceiling is hidden in mode 2.
void EHouse::SetNextWallMode()
{
    switch (mWallMode) {
    case 1:
        mWallMode = 2;
        break;
    case 2:
        mWallMode = 1;
        break;
    default:
        mWallMode = 1;
        break;
    }
    g_heightFade.SetCeilingForceInvisible(mWallMode == 2);
    if (mWalls) {
        mWalls->SetWallState(mWallMode);
        mLevel->SetWallFadeState(mWallMode);
    }
}

void EHouse::Draw(ERC *erc)
{
    if (mLevel) {
        SetupInterestFade();
        mWalls->UpdateWallFade(0);
        mLevel->Draw(erc);
    }
}

// Each room's light takes the time of day's colour, dimmed by how enclosed the room is.
void EHouse::UpdateRoomAmbient(const Level::LightingEntry &entry) const
{
    for (int i = 1; i < mNumRoomLights; i++) {
        EILight *light = mRoomLights[i];
        if (light) {
            light->SetIntensity(entry.mAmbientIntensity
                * GetRoomManager()->GetRoom(i)->GetAmbientLight());
            light->SetColor(*entry.mAmbientColor);
        }
    }
}

void EHouse::Cleanup()
{
    if (mObjects)
        mObjects->RemoveObjectsFromHouse(mLevel);
    CleanUpRoomLights();
    DestroyWalls();
    EIFloor::DestroyFloors();
    delete mObjects;
    mObjects = 0;
    mLevel->InitializeLightingGrid();
    mLevel->SetRoomCount(0);
    RESOURCE_DELREF(mLevel);
    field_0x20 = 0;
    field_0x10 = true;
    field_0x18 = 0;
}

void EHouse::DestroyWalls()
{
    if (mWalls) {
        delete mWalls;
        mWalls = 0;
    }
    mLevel->ResetLightLocations();
}

void EHouse::CleanUpRoomLights()
{
    if (mRoomLights) {
        for (int i = 1; i < mNumRoomLights; i++) {
            if (mRoomLights[i]) {
                mLevel->RemoveLight(mRoomLights[i]);
                delete mRoomLights[i];
            }
        }
        delete[] mRoomLights;
        mRoomLights = 0;
    }
}

void EHouse::InsertHouseObject(EOrderTableData *data)
{
    if (mLevel && data) {
        data->mOwner = &mInstance;
        mLevel->InsertHouseObject(data);
    }
}

void EHouse::Refresh() const
{
    _quickdataman.MakeSpace();
}
