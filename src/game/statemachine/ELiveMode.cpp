#include "game/statemachine/ELiveMode.h"
#include "game/CameraDirector.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/ObjectModule.h"
#include "engine/manager/EShaderManager.h"
#include "common/ERQuickdata.h"
#include "game/level/EIStaticModel.h"
#include "game/level/EResource.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/statemachine/ProfileLoadStages.h"

ELiveMode::ELiveMode()
{
    mState = EGameStateId(1);
    mShader = 0;
    mInitialized = false;
    mDontDraw = true;
    field_0xc = 0;
    field_0x10 = 0.0f;
    _gd.mLoadInfo = this;
    mIntroLot = -1;
}

// Wii: clears _gd's pointer to the mode, then EGameState's destructor and operator delete,
// which PS2 inlines.
ELiveMode::~ELiveMode()
{
    _gd.mLoadInfo = 0;
}

// Wii: SetLockState, Disable, SetDontDraw and SetIsIntroPlaying, each a call there.
void ELiveMode::TriggerIntroCamera(CameraDirector *camera)
{
    field_0xc = 1;
    if (camera) {
        camera->SetLockState();
        camera->Disable();
        SetDontDraw(true);
        camera->SetIsIntroPlaying(true);
    }
}

void ELiveMode::PauseAllSounds()
{
}

// Whether the house is one of three; the numbers are the Wii's too. Name ours.
static inline bool IsSpecialHouse()
{
    if (_globals.mCasMode)
        return false;
    int house = Globs::pNghResFile->GetCurrentHouse() - 1;
    return house == 2 || house == 10 || house == 11;
}

// The intro ends once a family member is awake and in sight. Nothing uses the test of the house: the
// Wii keeps its compares, and PS2 only the load of mCasMode.
bool ELiveMode::EndIntroCamera(CameraDirector *camera, ESimsCam *cam) const
{
    bool end = false;
    if (camera && GetObjectModule()->IsFamilyMemberAwakeAndVisible())
        end = true;
    if (end) {
        IsSpecialHouse();
        camera->Enable();
        camera->ReleaseToGameCamera();
        if (cam)
            cam->SetActiveNoiseSetting(kCameraNoiseNone);
    }
    return end;
}

void ELiveMode::Init(int a)
{
    ProfileLoadStages_Init();
    _gd.mChangeHouseFlag = 0;
    GetObjectFolder()->FreeUnusedData();
    field_0x2c = 0;
    field_0x14 = 0;
    field_0x18 = 0;
    RESOURCE_DELREF(mShader);
    mShader = _shaderman.AddRef(0x9F93FF74, 0, 0);
    _gd.field_0xa0 = 0;
    _gd.field_0xa4 = 0;
}

// Each lot has its own animation, and leaving Create a Sim another, which plays around the
// selected Sim.
bool ELiveMode::StartIntroCamera(CameraDirector *camera, ESimsCam *cam)
{
    if (cam)
        cam->Reset();
    if (camera) {
        camera->Enable();
        if (cam)
            camera->RegisterCurrentCamera(cam, true);
        ERQuickdata *quickdata = _quickdataman.AddRef(0x0C33DB41, 0, 0);
        const AnimRef *anim = 0;
        const ERQTable *table = quickdata->GetTable("AnimRef");
        EString text;
        const char *name;
        if (!_globals.mCasMode) {
            mIntroLot = Globs::pNghResFile->GetCurrentHouse() - 1;
            text.Format("cam_intro_lot%02u_story_part01", mIntroLot + 1);
            name = text.c_str();
        } else {
            name = "cam_transition_cas_exit";
        }
        if (name)
            anim = (const AnimRef *)quickdata->GetRow(table, name);
        if (!anim)
            return false;
        bool attached = false;
        if (_globals.mCasMode && camera && cam && _globals.mPlayerPerson && _globals.mPlayerPerson->mESimPerson) {
            camera->AttachDummy(0, &((EIStaticModel *)_globals.mPlayerPerson->mESimPerson)->mOrient);
            attached = true;
        }
        if (camera->StartAnim(anim, attached, false)) {
            cam->SetActiveNoiseSetting((CameraNoiseSetting)0);
            camera->Update();
            camera->Disable();
            return true;
        }
    }
    return false;
}
