#include "game/statemachine/LiveModeInitState.h"
#include "common/EGlobal.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/resource/EResourceLoader.h"
#include "engine/utility/EVibrate.h"
#include "game/AptViewer.h"
#include "game/BG.h"
#include "game/CameraDirector.h"
#include "game/EHouse.h"
#include "game/EMemoryMeterWin.h"
#include "game/ESimsDataManager.h"
#include "game/GameData.h"
#include "game/PlumbBob.h"
#include "game/interactor/CameraManager.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/AmbientScorePlayer.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/statemachine/LevelGlobalData.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/statemachine/MUStateMachine.h"
#include "game/statemachine/ProfileLoadStages.h"
#include "weather/WeatherManager.h"

extern u32 g_liveModeLoadStartTime; // 0x4928E8  when the lot's data started loading. Name ours

// A jump table of its own, so the file holds nothing else (see rebuild/README.md). The first
// lot of a game loads in 33 stages, much as ChangeHouseLoadHouse::Update loads a later one.
void LiveModeInitState::Update(float seconds)
{
    if (_gd.field_0x8c) {
        if (!BGCall_IsComplete())
            return;
        if (field_0x1c)
            DatasetFinishAddRefAsync();
        OwnerReturnFromState(0);
        return;
    }
    bool done = false;
    int stage = GetStage();
    _gd.StageStartFrame();
    ProfileLoadStages_Tick(stage);
    switch (stage) {
    case 0:
        GetWeatherManager()->Suspend();
        _gd.mLoadInfo->field_0x20 = 1;
        GetSoundPlayer()->SetGameMode(3);
        if (!LoadingScreenStateMachine::LoadInProgressOutOfLine())
            break;
        field_0x1c = 0xEE691070;
        _datasetman.EResourceManager::AddRefAsync(0xEE691070);
        NextStage();
        break;
    case 1:
        if (!_datasetman.GetRef(field_0x1c))
            break;
        InteractorModule::InitializeInteractorModule();
        _datasetman.EResourceManager::DelRef(field_0x1c, 0);
        field_0x1c = 0;
        NextStage();
        break;
    case 2:
        _globals.SetUIUpdateEnable(false);
        if (_globals.mCameraDirector)
            _globals.mCameraDirector->Reset();
        NextStage();
        break;
    case 3:
        GetObjectFolder()->ClearAllCaches();
        GetRoomManager()->ResetRoomManager();
        NextStage();
    case 4: {
        if (_pResLoader->IsBusy())
            break;
        _pResLoader->FreeUnreferencedResources();
        g_liveModeLoadStartTime = timeGetTime();
        char name[64];
        Sprintf(name, "lot_preobj%02d", _globals.mTransitionLot);
        _datasetman.AddRefAsync(name);
        _datasetman.AddRefAsync("gameglobal");
        field_0x1c = LoadHousePreloadDataset(_globals.mTransitionLot, "");
        GetSoundPlayer()->QuietAll();
        NextStage();
        break;
    }
    case 5: {
        if (!_datasetman.GetRef(field_0x1c))
            break;
        GetNeighborhood()->mLotHelper.AddRefObjectsInLot(_globals.mTransitionLot);
        _datasetman.EResourceManager::DelRef(field_0x1c, 0);
        _datasetman.EResourceManager::DelRef("gameglobal", 1);
        char name[64];
        Sprintf(name, "lot_preobj%02d", _globals.mTransitionLot);
        _datasetman.EResourceManager::DelRefAsync(name, 1);
        field_0x1c = 0;
        GetSoundPlayer()->QuietAll();
        GetSoundPlayer()->EnableSound(false);
        LoadLevelGlobalData();
        _globals.mHouse = 0;
        Globs::pNghResFile->SetCurrentHouse(_globals.mTransitionLot);
        LotManager::InstanceOutOfLine()->LotEntered(_globals.mTransitionLot);
        NextStage();
    }
    case 6:
        if (!BGCall_IsComplete())
            break;
        BGCall_SetCurHouse();
        NextStage();
        break;
    case 7:
        if (!BGCall_IsComplete())
            break;
        GetNeighborhood()->mLotHelper.DelRefObjectsInLot(_globals.mTransitionLot);
        NextStage();
        break;
    case 8:
        MUStateMachine::MURequest((MUStateMachine::eMURequest)1);
        NextStage();
        break;
    case 9: {
        int result = MUStateMachine::MUPollForResult((MUStateMachine::eMURequest)1);
        if (result == 1) {
            NextStage();
            break;
        }
        if (result == 2 || result == 3)
            MUStateMachine::MURequest((MUStateMachine::eMURequest)1);
        break;
    }
    case 10:
        if (_pResLoader->IsBusy())
            break;
        NextStage();
        break;
    case 11:
        if (!BGCall_IsComplete())
            break;
        BGCall_LoadHouse();
        NextStage();
        break;
    case 12:
        if (!BGCall_IsComplete())
            break;
        NextStage();
        break;
    case 13:
        if (_pResLoader->IsBusy())
            break;
        field_0x1c = 0;
        NextStage();
        break;
    case 14:
        field_0x1c = 0;
        NextStage();
    case 15:
        if (_gd.IsAuthorMode()) {
            int id = 0;
            if (_gd.GetPlayer() && _gd.GetPlayer()->GetPrimaryNeighbor())
                id = _gd.GetPlayer()->GetPrimaryNeighbor()->GetID();
            _gd.SetInitialSimSelection(id);
        } else {
            _gd.SetInitialSimSelectionFromSimulator();
        }
        NextStage();
        break;
    case 16:
        GetObjectModule()->SelectPlayerSims();
        if (_gd.IsAuthorMode()) {
            FTilePt tile;
            tile.Set(5, 5);
            FindGoodLocationParams params;
            params.SetStartLocation(tile, 1);
            params.SetPreferEmptyTiles(true);
            params.SetEditableTilesOnly(true);
            params.SetStayInRoom(false);
            int found = 0;
            if (_globals.GetSelectedPerson())
                found = _globals.GetSelectedPerson()->FindGoodLocation(params, &tile);
            if (found) {
                _globals.GetSelectedPerson()->Place(tile, 0, 0, 0);
                _globals.GetSelectedPerson()->ForceLocation();
            }
        }
        NextStage();
        break;
    case 17: {
        s16 mode = 1;
        if (_gd.IsAuthorMode())
            mode = 4;
        GetSimulator()->SetMode(mode);
        GetSimulator()->Resume();
        GetSimulator()->SetGlobal(0x18, 0);
        GetWeatherManager()->Resume(GetSimulator()->GetCurrentGameTime());
        NextStage();
    }
    case 18:
        if (!BGCall_IsComplete())
            break;
        BGCall_CurHouseInit();
        NextStage();
        break;
    case 19:
        if (!BGCall_IsComplete())
            break;
        NextStage();
    case 20:
        NextStage();
    case 21:
        if (!BGCall_IsComplete())
            break;
        _gd.GetPlayerCamera()->UpdateWin();
        _globals.SetUIUpdateEnable(true);
        _gd.mLoadInfo->field_0x20 = 0;
        NextStage();
        break;
    case 22:
        if (!BGCall_IsComplete())
            break;
        NextStage();
        break;
    case 23:
        NextStage();
        break;
    case 24:
        _globals.field_0x47c = 0;
        _globals.field_0x484 = 0;
        NextStage();
        break;
    case 25:
        if (!BGCall_IsComplete())
            break;
        BGCall_FlushResQueue();
        NextStage();
        break;
    case 26:
        if (!BGCall_IsComplete())
            break;
        NextStage();
    case 27:
        NextStage();
        break;
    case 28:
        if (_globals.mHouse)
            _globals.mHouse->Update();
        NextStage();
        break;
    case 29:
        if (_globals.mHouse)
            _globals.mHouse->Update();
        field_0x1c = 0xE574F626;
        _datasetman.EResourceManager::AddRefAsync(0xE574F626);
        NextStage();
        break;
    case 30:
        if (!_datasetman.GetRef(field_0x1c))
            break;
        if (_globals.field_0x494) {
            _globals.field_0x494 = 0;
            _gd.mLoadInfo->field_0x14 = 1;
            _gd.mLoadInfo->field_0x18 = 0;
            GetSimulator()->Pause();
            _globals.mVibrate->StopAllVibration();
        }
        _gd.mLoadInfo->SetGoingToNeighborhoodMode(false);
        if (_gd.IsAuthorMode()) {
            _gd.GetPlayerCamera()->Reset();
            _gd.mLoadInfo->SetDontDraw(false);
            _globals.SetUIUpdateEnable(true);
            _globals.SetUIDrawEnable(true);
            LoadingScreenStateMachine::LoadFinishing();
            _globals.mCameraDirector->LetterBox(false);
        } else if (!_gd.mLoadInfo->GetIntroCameraState()) {
            _gd.mLoadInfo->TriggerIntroCamera(_globals.mCameraDirector);
            if (_gd.field_0x74)
                _gd.mLoadInfo->field_0x10 = 10.0f;
        }
        if (GetHouse()) {
            if (_globals.mTransitionType == 4) {
                s16 id = _gd.GetPlayer()->GetPrimaryNeighbor()->GetID();
                LotManager::InstanceOutOfLine()->PerformLotToLotTransition(
                    id, _globals.mPreviousLot, GetNeighborhood()->GetHouseNumber(), 0);
            }
            GetHouse()->EnterLiveMode();
            InventoryItems::GiveBasicItems();
        }
        NextStage();
    case 31:
        if (_globals.mHouse) {
            if (!BGCall_IsComplete())
                break;
            GetSoundPlayer()->EnableSound(true);
            BGCall_SetGameModeAndResumeSounds();
            NextStage();
            break;
        }
        NextStage();
        break;
    case 32:
        if (!BGCall_IsComplete())
            break;
        PlumbBob::StartupAll();
        InteractorModule::InteractorManager::GetSingleton()->Update(_dt);
        if (!_gd.mHudTarget)
            _gd.mHudTarget = new HUDTarget;
        _datasetman.EResourceManager::DelRef(field_0x1c, 0);
        field_0x1c = 0;
        _gd.mLoadInfo->SetInitialized(true);
        // Every other lot's saved contents go, unless a failed save or load came from a menu.
        for (u32 i = 1; i <= NghResFile::GetNumHouses(); i++) {
            if (i != Globs::pNghResFile->GetCurrentHouse() && !_globals.field_0x4b8)
                Globs::pNghResFile->FlushHouseContents(i);
        }
        _gd.mChangeHouseFlag = 1;
        OwnerReturnFromState(0);
        done = true;
        if (_globals.mHouse)
            GetMemoryMeterWin(&_gd)->PollMemoryLevels();
        NextStage();
        break;
    default:
        return;
    }
    _gd.StageEndFrame("LiveModeInitState::Update()", stage, GetStage());
    if (done) {
        const char *mode;
        if (_gd.mGameState == 3)
            mode = "StoryMode";
        else if (_gd.mGameState == 2)
            mode = "Continue";
        else if (_gd.mGameState == 4)
            mode = "FreePlay";
        else
            mode = "Unknown";
        _gd.StageEnd("LiveModeInitState::Update()", mode, false);
        ProfileLoadStages_Done();
    }
}
