#include "game/statemachine/ChangeHouseLoadHouse.h"
#include "common/EGlobal.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/resource/EResourceLoader.h"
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
#include "game/statemachine/LevelGlobalData.h"
#include "game/statemachine/MUStateMachine.h"
#include "game/statemachine/ProfileLoadStages.h"
#include "game/statemachine/StateMachineFlow.h"
#include "weather/WeatherManager.h"

extern u32 g_houseLoadStartTime; // 0x4928EC  when the lot's data started loading. Name ours

// A jump table of its own, so the file holds nothing else (see rebuild/README.md). Loads the
// next lot in 27 stages, one or more a frame; each waits for the background thread or the
// loader before it moves on. Returns 2 to its owner when the lot is up, 1 when it gave up.
void ChangeHouseLoadHouse::Update(float seconds)
{
    if (_gd.field_0x8c) {
        if (!BGCall_IsComplete())
            return;
        if (field_0x1c) {
            _datasetman.EResourceManager::DelRefAsync(field_0x1c, 1);
            field_0x1c = 0;
        }
        GetStateMachine()->OwnerReturnFromState(1);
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
        _globals.SetUIUpdateEnable(false);
        field_0x1c = 0xEE691070;
        _datasetman.EResourceManager::AddRefAsync(0xEE691070);
        if (_gd.mHudTarget)
            _gd.mHudTarget->NotifyLotEndOccured();
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
        _gpAptViewer->NewCallFunction("hideBlackPoly", 0, 0, 0);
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
        if (_globals.mCameraDirector)
            _globals.mCameraDirector->Reset();
        NextStage();
        break;
    case 3: {
        if (_pResLoader->IsBusy())
            break;
        _pResLoader->FreeUnreferencedResources();
        g_houseLoadStartTime = timeGetTime();
        char name[64];
        Sprintf(name, "lot_preobj%02d", _globals.mTransitionLot);
        _datasetman.AddRefAsync(name);
        _datasetman.AddRefAsync("gameglobal");
        field_0x1c = LoadHousePreloadDataset(_globals.mTransitionLot, "");
        NextStage();
        break;
    }
    case 4: {
        if (!_datasetman.GetRef(field_0x1c))
            break;
        GetNeighborhood()->mLotHelper.AddRefObjectsInLot(_globals.mTransitionLot);
        _datasetman.EResourceManager::DelRef(field_0x1c, 0);
        _datasetman.EResourceManager::DelRef("gameglobal", 1);
        char name[64];
        Sprintf(name, "lot_preobj%02d", _globals.mTransitionLot);
        _datasetman.EResourceManager::DelRefAsync(name, 1);
        field_0x1c = 0;
        _gd.field_0x88 = 0;
        LoadLevelGlobalData();
        _globals.mHouse = 0;
        Globs::pNghResFile->SetCurrentHouse(_globals.mTransitionLot);
        LotManager::InstanceOutOfLine()->LotEntered(_globals.mTransitionLot);
        NextStage();
    }
    case 5:
        if (!BGCall_IsComplete())
            break;
        BGCall_SetCurHouse();
        NextStage();
        break;
    case 6:
        if (!BGCall_IsComplete())
            break;
        GetNeighborhood()->mLotHelper.DelRefObjectsInLot(_globals.mTransitionLot);
        MUStateMachine::MURequest((MUStateMachine::eMURequest)1);
        GetSoundPlayer()->QuietAll();
        NextStage();
        break;
    case 7: {
        int result = MUStateMachine::MUPollForResult((MUStateMachine::eMURequest)1);
        if (result == 2 || result == 3) {
            MUStateMachine::MURequest((MUStateMachine::eMURequest)1);
            break;
        }
        if (result != 1)
            break;
        GetSoundPlayer()->QuietAll();
        GetSoundPlayer()->EnableSound(false);
        GetHouse()->SetFamilyToNull();
        NextStage();
        break;
    }
    case 8:
        NextStage();
    case 9:
        if (_simsdataman.GetLoadProgress() >= 0.0f)
            break;
        if (_pResLoader->IsBusy())
            break;
        NextStage();
    case 10:
        if (!BGCall_IsComplete())
            break;
        BGCall_LoadHouse();
        NextStage();
        break;
    case 11:
        if (!BGCall_IsComplete())
            break;
        if (_pResLoader->IsBusy())
            break;
        NextStage();
        break;
    case 12:
        field_0x1c = 0;
        NextStage();
    case 13:
        NextStage();
        break;
    case 14:
        NextStage();
    case 15:
        NextStage();
    case 16:
        if (!BGCall_IsComplete())
            break;
        BGCall_CurHouseInit();
        NextStage();
        break;
    case 17:
        if (!BGCall_IsComplete())
            break;
        _gd.GetPlayerCamera()->UpdateWin();
        _globals.SetUIUpdateEnable(true);
        _gd.mLoadInfo->field_0x20 = 0;
        NextStage();
        break;
    case 18:
        if (!BGCall_IsComplete())
            break;
        NextStage();
    case 19:
    case 20:
        _globals.mHouse->Update();
        NextStage();
        break;
    case 21:
        GetHouse()->EnterLiveMode();
        InventoryItems::GiveBasicItems();
        NextStage();
    case 22:
        GetSoundPlayer()->EnableSound(true);
        if (!BGCall_IsComplete())
            break;
        BGCall_SetGameModeAndResumeSounds();
        field_0x1c = 0xE574F626;
        _datasetman.EResourceManager::AddRefAsync(0xE574F626);
        NextStage();
        break;
    case 23: {
        if (!BGCall_IsComplete())
            break;
        if (!_datasetman.GetRef(field_0x1c))
            break;
        s16 mode = 1;
        if (_gd.IsAuthorMode())
            mode = 4;
        GetSimulator()->SetMode(mode);
        GetSimulator()->Resume();
        GetSimulator()->SetGlobal(0x18, 0);
        PlumbBob::StartupAll();
        _globals.field_0x47c = 0;
        GetObjectFolder()->FreeUnusedData();
        NextStage();
        break;
    }
    case 24:
        GetWeatherManager()->Resume(GetSimulator()->GetCurrentGameTime());
        _gd.mLoadInfo->SetGoingToNeighborhoodMode(false);
        _gd.GetPlayerCamera()->Reset();
        _gd.mLoadInfo->SetDontDraw(false);
        _globals.SetUIUpdateEnable(true);
        _globals.SetUIDrawEnable(true);
        if (_globals.mTransitioningNeighbor) {
            _gd.SetInitialSimSelection(_globals.mTransitioningNeighbor);
            GetObjectModule()->SelectPlayerSims();
            _globals.mTransitioningNeighbor = 0;
        } else {
            int id = 0;
            if (_gd.GetPlayer() && _gd.GetPlayer()->GetPrimaryNeighbor())
                id = _gd.GetPlayer()->GetPrimaryNeighbor()->GetID();
            _gd.SetInitialSimSelection(id);
        }
        NextStage();
        break;
    case 25:
        if (_gd.GetPlayer() && _gd.GetPlayer()->GetPrimaryNeighbor()) {
            Neighbor *neighbor = _gd.GetPlayer()->GetPrimaryNeighbor();
            s16 id = neighbor->GetID();
            LotManager::InstanceOutOfLine()->PerformLotToLotTransition(
                id, neighbor->GetNeighborPersonData(0x2b), GetNeighborhood()->GetHouseNumber(),
                Globs::pEORGlobals->mTransitionID);
        }
        NextStage();
        break;
    case 26:
        _gd.field_0xa0 = 1;
        _gd.field_0xa4 = 1;
        if (!_gd.mHudTarget)
            _gd.mHudTarget = new HUDTarget;
        else
            _gd.mHudTarget->NotifyLotStartOccured();
        _datasetman.EResourceManager::DelRef(field_0x1c, 0);
        field_0x1c = 0;
        if (_globals.mHouse)
            GetMemoryMeterWin(&_gd)->PollMemoryLevels();
        GetStateMachine()->OwnerReturnFromState(2);
        done = true;
        break;
    default:
        return;
    }
    _gd.StageEndFrame("ChangeHouseLoadHouse::Update()", stage, GetStage());
    if (done) {
        _gd.StageEnd("ChangeHouseLoadHouse::Update()", "ChangeHouse", false);
        ProfileLoadStages_Done();
    }
}
