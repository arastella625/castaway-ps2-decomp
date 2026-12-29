#include "game/EHouse.h"
#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "game/EIFloor.h"
#include "game/animation/SAnimator2.h"
#include "game/interactor/Interactor.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/EIWallPart.h"
#include "game/level/ELevelManager.h"
#include "engine/core/EEngine.h"
#include "engine/graphics/EGraphics.h"
#include "engine/manager/EModelManager.h"
#include "common/StringFunctions.h"

// Wii: Level::LightingEntry, one row of a lighting sequence. Only what UpdateRoomAmbient reads.
struct Level::LightingEntry {
    u8 pad_0x0[0x10];
    const EVec3 *mAmbientColor; // 0x10
    f32 mAmbientIntensity;      // 0x14
};

void SetupInterestFade(); // 0x3176B8, Wii's name

// Wii: s_houseNames, the houses' names by number less one.
extern const char *s_houseNames[]; // 0x49A9C0

// Wii: GetHouseNameText; the out-of-line copy (0x347640) and EHouse::GetHouseName both inline it,
// so it has an inline twin here. NghResFile's count is unsigned, but the compare is signed.
static inline const char *GetHouseNameTextInline(int index)
{
    int i = index - 1;
    if (i < 0)
        i = 0;
    else if (i > (int)NghResFile::GetNumHouses() - 1)
        i = NghResFile::GetNumHouses() - 1;
    return s_houseNames[i];
}

inline const char *EHouse::GetHouseNameInline()
{
    return GetHouseNameTextInline(mLot);
}

// Wii: EHouse(pos, lot, level, objects, walls, unused, last). The position's coordinates are
// stored swapped, on the Wii too. Without a level it loads lot_NN, offset by _globals+0x164, by
// name when that offset is set and by the house's level ID otherwise.
EHouse::EHouse(const EVec2 &pos, int lot, ERLevel *level, bool objects, bool walls, bool c, bool d)
{
    mLevel = 0;
    field_0x20 = 0;
    mNumRoomLights = 0;
    mRoomLights = 0;
    field_0x0 = d;
    mLot = lot;
    mWallMode = 1;
    mPos.x = pos.y;
    mPos.y = pos.x;
    field_0x14 = 0;
    field_0x10 = 1;
    mWalls = walls ? new ERoom : 0;
    mObjects = objects ? new EIObjectMan(this) : 0;
    if (!level) {
        u32 id = _globals.GetHouseLevelId(GetHouseNameInline());
        char name[64];
        Sprintf(name, "lot_%02d", lot + _globals.field_0x164);
        if (_globals.field_0x164)
            mLevel = (ERLevel *)_levelman.AddRef(name, 0, 0);
        else
            mLevel = (ERLevel *)_levelman.AddRef(id, 0, 0);
        _pEngine->mCurrentLevel = mLevel; // Wii: SetCurrentLevel, inlined, in each branch
    } else {
        mLevel = level;
        level->AddRef();
        _pEngine->mCurrentLevel = mLevel;
    }
    if (mLevel) {
        mLevel->SetDayNightLightTable(_globals.GetHouseLightingSequence(mLot));
        mLevel->SetSunYawOffset(0.0f);
        field_0x20 = _modelman.GetRef(mLevel->GetResId());
        mLevel->SetDrawWallShadowsFunc(EIWallPart::DrawOutsideShadows);
    }
    field_0xc = 0;
    field_0x18 = 0;
    mOrderEntry.SetDefaults();
}

const char *GetHouseNameText(int index)
{
    return GetHouseNameTextInline(index);
}

const char *EHouse::GetHouseName()
{
    return GetHouseNameInline();
}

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
                * GetRoomManager()->GetRoom(i)->GetAmbientLightMultiplier());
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

void EHouse::Init()
{
    BuildHouse();
    field_0x14 = 1;
}

// Everything of the house that depends on its rooms, again after a wall or a door changed.
void EHouse::ReCalcHouse()
{
    if (mLevel && field_0x18) {
        _pGfx->Flush();
        CleanUpRoomLights();
        DestroyWallsInline();
        EIFloor::DestroyFloors();
        mNumRoomLights = GetRoomManager()->GetMaxRoomId() + 1;
        mLevel->ClearWallIndexSaves();
        mWalls = new ERoom;
        mWalls->Init();
        if (!field_0x0) {
            mLevel->ResetLightLocations();
            mLevel->UpdateRooms(mNumRoomLights);
            InitRoomLighting();
            EIFloor::CreateFloors(this);
            GetObjectModule()->UpdateInteractionInfluences();
        }
        if (mObjects)
            mObjects->ReOrientHouse(false);
        SAnimator2::SetWallArrayDirty();
    }
}

void EHouse::BuildHouse()
{
    _pGfx->Flush();
    EBound3 bounds = mLevel->CalcBounds();
    EBoundSphere sphere;
    bounds.CalcBoundSphere(sphere);
    field_0x10 = 1;
    if (field_0x14)
        Cleanup();
    if (mObjects) {
        mObjects->Init();
        mObjects->PostLoad();
    }
    mLevel->ClearWallIndexSaves();
    mWalls->Init();
    mLevel->CreateMidLotObjects();
    if (!field_0x0) {
        mNumRoomLights = GetRoomManager()->GetMaxRoomId() + 1;
        mLevel->UpdateRooms(mNumRoomLights);
        InitRoomLighting();
    }
    field_0x18 = 1;
    SAnimator2::SetIsRaining(false);
}
