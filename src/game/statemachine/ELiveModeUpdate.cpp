#include "game/statemachine/ELiveModeInline.h"
#include "common/ERQuickdata.h"
#include "engine/effects/EffectsManager.h"
#include "engine/manager/EShaderManager.h"
#include "game/AptViewer.h"
#include "game/CameraDirector.h"
#include "game/EHouse.h"
#include "game/EIFloor.h"
#include "game/EPictureInPicture.h"
#include "game/ESpriteRender.h"
#include "game/GameData.h"
#include "game/PlumbBob.h"
#include "game/SimCache.h"
#include "game/animation/SAnimator2.h"
#include "game/interactor/CameraManager.h"
#include "game/interactor/InteractorManager.h"
#include "game/level/SequenceManager.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core/cGZSndSys.h"
#include "game/simulator/core2/Path.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/ui/core/OptionsRecon.h"
#include "weather/WeatherManager.h"
#include "common/EVec4.h"
#include "game/level/EIStaticModel.h"

extern u32 g_levelShaders[4]; // 0x4928D8
void AptPartialGarbageCollection();
// cXPerson.h has it as an ordinary member, but no one passes it an object.
void CleanupMotiveStatics() __asm__("CleanupMotiveStatics__8cXPerson");
extern f32 _dt;     // 0x49FDC4
extern f32 _gamedt; // 0x49FDC8

// Wii: UnloadLevelGlobalData; inlined on PS2, as in ChangeHouseUnloadHouse.cpp.
inline void UnloadLevelGlobalData()
{
    for (int i = 0; i < 4; i++)
        _shaderman.DelRef(g_levelShaders[i], 1);
    cGZSndSys::FreeUnusedSounds();
    Path::DeallocateAllPathData();
    XRoute::DeallocateAllPathData();
    cXPerson::DeleteCollisionGrid();
    EIFloor::UnloadCeilingShader();
    SAnimator2::DeallocateStaticAnimationElements();
    AptPartialGarbageCollection();
    cFixedWorld *world = GetFixedWorld();
    if (world) {
        world->DeleteArrays();
        world->SetSize(8, 8, false);
    }
}

void ELiveMode::Reset(int a)
{
    if (g_pBoxX) {
        g_pBoxX->mModeManager.FadeOutMusic(0x20);
        g_pBoxX->mModeManager.FadeOutSFX(0x20);
    }
    if (GetSoundPlayer())
        GetSoundPlayer()->SetGameMode(3);
    UnloadLevelGlobalData();
    _globals.mVibrate->StopAllVibration();
    if (mShader) {
        mShader->DelRef();
        mShader = 0;
    }
    PlumbBob::ShutdownAll();
    InteractorModule::ShutdownInteractorModule();
    _globals.mCam = 0;
    if (GetWeatherManager())
        GetWeatherManager()->Suspend();
    _globals.ClearCurHouse();
    mInitialized = false;
    mDontDraw = true;
    if (GetObjectModule())
        GetObjectModule()->mKillQueue.clear();
    ObjectFolder *folder = GetObjectFolder();
    if (folder)
        folder->FreeUnusedData();
    CleanupMotiveStatics();
    Effects::EffectsManager::GetSingleton()->DeleteAll();
    if (folder)
        folder->ClearAllCaches();
    if (GetRoomManager())
        GetRoomManager()->ResetRoomManager();
}

void ELiveMode::QuitToMainMenu()
{
    _gd.mDrawGameStates = 0;
    _globals.mAptViewer->mUseButtonFilters = 0;
    mGoingToNeighborhood = 0;
    PlumbBob::ShutdownAll();
    GetObjectModule()->KillAllObjects();
    InteractorModule::ShutdownInteractorModule();
    Globs::pHouse->SetFamilyToNull();
    if (!_globals.field_0x4b8)
        GetNeighborhood()->GetSimCache()->ClearSimCache();
    GetSoundPlayer()->QuietAll();
    _gd.field_0x84 = 1;
    g_pGameStateMan->KillState();
    GetSimulator()->SetMode(0);
    GetSimulator()->Pause();
}

bool ELiveMode::IsReadyForUpdate()
{
    if (_gd.field_0x8c) {
        if (!LoadingScreenStateMachine::LoadInProgressOutOfLine()) {
            GotoStartMode();
        } else if (LoadingScreenStateMachine::IsFadedIn()) {
            QuitToMainMenu();
            _gd.field_0x90 = 1;
            _gd.field_0x8c = 0;
        }
        return false;
    }
    if (!mInitialized) {
        CallStateInline(StateMachineManager::GetManager()->FindMachineById(kSimsMachine), 0x12);
        return false;
    }
    _gd.mDrawGameStates = 1;
    if (_gd.field_0xa0) {
        if (--_gd.field_0xa4 <= 0) {
            _gd.field_0xa0 = 0;
            _gd.GetPlayerCamera()->CenterOnSelectedSim();
        }
        _gd.mChangeHouseFlag = 1;
    }
    if (mGoingToNeighborhood) {
        if (_globals.field_0x48c) {
            ChangeHouse();
        } else {
            QuitToMainMenu();
            return false;
        }
    }
    if (field_0x14 == 1) {
        field_0x14 = 0;
        GetSimulator()->Resume();
        return false;
    }
    return true;
}

#ifdef NON_MATCHING
// 242 of 262 words match aligned; all that differs is the free will clamp. The game keeps the
// simulator pointer and the global in $v1 and -1 in $v0; ours has them in $v0, $a0 and $v1, so
// the clamp needs a copy. Tried: the clamp as a conditional, an if chain and an inline, int
// and s16 locals, a second local, a switch, both orders of the test, GetGlobal and the array.
void ELiveMode::Update()
{
    if (!IsReadyForUpdate())
        return;
    if (!field_0x20) {
        _globals.SetCameraDirector(_globals.mCameraDirector);
        _globals.SetCam(_gd.GetPlayerCamera());
    }
    if (_gd.GetPlayerCamera())
        CameraManager::GetSingleton()->SetCamera(_gd.GetPlayerCamera());
    GetSimulator()->Simulate();
    _globals.mCameraDirector->Update();
    if (field_0xc)
        UpdateIntroCamera();
    GetRoomManager()->UpdateRooms();
    _globals.mSpriteRenderMan->Update();
    if (_gd.field_0x8c)
        return;
    if (!field_0x20) {
        f32 speed;
        if (GetSimulator()->IsPausedAtAll())
            speed = 0.0f;
        else
            speed = GetSimulator()->GetSpeedMultiplier();
        _gamedt = speed * _dt;
    } else {
        _gamedt = 0.0f;
    }
    if (_globals.mHouse) {
        ESimsCam *camera = 0;
        if (!field_0x20)
            camera = _gd.GetPlayerCamera();
        if (camera) {
            _globals.SetCameraDirector(_globals.mCameraDirector);
            _globals.SetCam(camera);
        }
        _globals.mHouse->Update();
    }
    SequenceManager::GetSingleton()->UpdateSequenceManager(_dt);
    if (_globals.mPictureInPicture)
        _globals.mPictureInPicture->Update();
    GetSimulator()->RestoreTrueDt();
    _globals.mVibrate->UpdateVibration();
    s16 freeWill = GetSimulator()->mGlobals[0x27];
    if (freeWill == -1) {
        cXObject::SetFreeWill(_globals.mOptionsRecon->mFreeWill);
        cXObject::SetFreeWillClassic(_globals.mOptionsRecon->mFreeWillClassic);
    } else {
        freeWill = freeWill < 0 ? 0 : freeWill > 1 ? 1 : freeWill;
        cXObject::SetFreeWill(freeWill == 1);
        cXObject::SetFreeWillClassic(freeWill == 1);
    }
    if (_globals.field_0x47c || _globals.field_0x484) {
        GetNeighborhood()->SaveHouse(Globs::pNghResFile);
        GetNeighborhood()->Save(Globs::pNghResFile, GetSaveFileVersion());
        if (_globals.mHouse)
            _globals.field_0x488 = _globals.mHouse->mLot;
        if (_globals.field_0x47c) {
            _globals.field_0x47c = 0;
            SetGoingToNeighborhoodMode(true);
            LoadingScreenStateMachine::StartingLoad(CLoadingScreen::TO_LOT);
            _globals.mVibrate->StopAllVibration();
        } else if (_globals.field_0x484) {
            GetSimulator()->SetMode(0);
            GetSimulator()->Pause();
            _globals.field_0x47c = 0;
            _globals.field_0x484 = 0;
        }
    }
    if (_globals.field_0x480 == 1) {
        if (!LoadingScreenStateMachine::LoadInProgressOutOfLine())
            GotoStartMode();
        else if (LoadingScreenStateMachine::IsFadedIn())
            _globals.field_0x480 = 0;
    }
    if (_globals.mHouse && !field_0x20) {
        f32 seconds = _dt;
        if (GetSimulator() && GetSimulator()->IsPausedAtAll())
            seconds = 0.0f;
        InteractorModule::InteractorManager::GetSingleton()->Update(seconds);
        CameraManager::GetSingleton()->Update();
        ESimsCam *camera = CameraManager::GetSingleton()->GetCamera();
        bool moved = false;
        if (camera)
            moved = camera->GetbMoved();
        if (moved)
            GetSoundPlayer()->NotifyViewChange();
    }
}
#endif

#ifdef NON_MATCHING
extern f32 _dtlim15; // 0x57B2E0  Wii's name: the frame time, at most a fifteenth of a second

// Wii: EVec4's operator!= with an EVec3, whose w is 1.
inline bool operator!=(const EVec4 &a, const EVec3 &b)
{
    return a.x != b.x || a.y != b.y || a.z != b.z || a.w != 1.0f;
}

// The camera goes back to the player and the interface comes back. The Wii has the calls twice.
inline void ResetIntroCamera(ELiveMode *mode)
{
    _globals.mCasMode = 0;
    _globals.mCameraDirector->Reset();
    _globals.mCameraDirector->LetterBox(false);
    _gd.GetPlayerCamera()->Reset();
    mode->SetDontDraw(false);
    _globals.SetUIUpdateEnable(true);
    _globals.SetUIDrawEnable(true);
}

// 240 of 257 words match aligned; what differs is the inlined IsTransitionLoad and the
// registers after it, as in HUDTarget::GetPlayerLocalizable: the game picks 0 or 1 with movn,
// ours makes the result with slti/xori. Tried: switches on 3 and 4 with and without a default,
// with the other values listed and with an enum, nested ifs, early returns, a range test.
void ELiveMode::UpdateIntroCamera()
{
    if (!_globals.IsTransitionLoad() || _globals.mSkipLotIntro || _globals.field_0x4c0) {
        field_0xc = 0;
        field_0x10 = 0.0f;
        ResetIntroCamera(this);
        LoadingScreenStateMachine::LoadFinishing();
        return;
    }
    bool ready = false;
    switch (field_0xc) {
    case 1:
        if (GetObjectModule()->IsFamilyMemberAwakeAndVisible() && _globals.field_0x190 && _globals.mCam
            && _globals.mPlayerPerson && _globals.mPlayerPerson->mESimPerson && !GetSimulator()->field_0xd4) {
            field_0x10 -= _dtlim15;
            if (field_0x10 < 0.0f) {
                EMat4 mat;
                CopyMat4(&mat, ((EIStaticModel *)_globals.mPlayerPerson->mESimPerson)->mOrient);
                const EVec4 &pos = *(EVec4 *)mat.m[3];
                ready = pos != EVec3(0.0f);
            }
        }
        if (ready) {
            field_0xc = 6;
            ResetIntroCamera(this);
            if (_globals.mTransitionType == 2)
                LoadingScreenStateMachine::LoadFinishing();
        }
        break;
    case 2:
        if (StartIntroCamera(_globals.mCameraDirector, _gd.GetPlayerCamera())) {
            field_0xc = 3;
        } else {
            field_0xc = 0;
            _globals.mCasMode = 0;
            _globals.mCameraDirector->Reset();
        }
        SetDontDraw(false);
        break;
    case 3:
        if (_globals.mCameraDirector) {
            if (_globals.mCameraDirector->IsInControl() && !_globals.mCameraDirector->IsLockedState())
                break;
            field_0xc = 4;
            _globals.mCameraDirector->SetHoldState(0.0f);
            _globals.mCameraDirector->Enable();
            field_0x10 = 10.0f;
        }
        break;
    case 4:
        if (_globals.mCameraDirector->IsInControl() && !_globals.mCameraDirector->IsHoldState()) {
            _globals.mCameraDirector->SetIsIntroPlaying(true);
            field_0xc = 6;
        } else if (!GetSimulator()->field_0xd4) {
            field_0x10 -= _dtlim15;
            if (field_0x10 < 0.0f) {
                field_0x10 = 0.0f;
                if (EndIntroCamera(_globals.mCameraDirector, _gd.GetPlayerCamera()))
                    field_0xc = 5;
            }
        }
        break;
    case 5:
        if (_globals.mCameraDirector && !_globals.mCameraDirector->IsInControl())
            field_0xc = 6;
        break;
    case 6:
        _globals.mCameraDirector->Enable();
        field_0xc = 0;
        _globals.mCasMode = 0;
        break;
    default:
        field_0xc = 0;
        _globals.mCasMode = 0;
        break;
    }
}
#endif
