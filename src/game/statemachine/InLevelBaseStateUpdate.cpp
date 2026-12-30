#include "game/statemachine/InLevelBaseState.h"
#include "common/EGlobal.h"
#include "game/ECheats.h"
#include "game/ESimsApp.h"
#include "game/GameData.h"
#include "game/UIDB.h"
#include "game/interactor/InteractorManager.h"
#include "game/level/EResource.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/statemachine/EGameState.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/statemachine/MUStateMachine.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/s2c/INGTarget.h"
#include "game/ui/targets/s2c/M2MTarget.h"
#include "game/ui/targets/s2c/O2TTarget.h"
#include "game/ui/targets/s2c/PCTTarget.h"
#include "game/ui/targets/tsc5/KBXTarget.h"
#include "game/ui/targets/tsc5/KNLTarget.h"
#include "game/ui/targets/tsc5/NV5Target.h"
#include "game/ui/targets/tsc5/PAZTarget.h"
#include "game/ui/targets/tsc5/PERTarget.h"
#include "game/ui/targets/tsc5/PlazaStore.h"
#include "game/ui/targets/tsc5/PPCTarget.h"
#include "game/ui/targets/tsc5/SVQTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ui/targets/tsc6/CLPTarget.h"
#include "game/ui/targets/tsc6/COLTarget.h"
#include "game/ui/targets/tsc6/GOLTarget.h"
#include "game/ui/targets/tsc6/PLNTarget.h"

// Wii: Update's own static, how far the way to the wardrobe has come.
extern int goingToCasStage; // 0x4928D0

int StartFire(); // 0x2C59F8  Wii's name

// Plain braces: a do-while (0) counts as a loop here and moves the registers.
#define DELETE_TARGET(target) \
    {                         \
        delete (target);      \
        (target) = 0;         \
    }

// `new` with the size the game asks for. Some of the screens' headers end before their last field.
#define NEW_TARGET(size) ::new (::operator new(size))

inline void EGameStateMan::Update()
{
    if (_globals.mCheats)
        _globals.mCheats->Update();
    mStates.GetValue(mCurrent)->Update();
}

// Runs the game, then acts on the flow request that is waiting: closes the screens that are up and
// opens the one asked for. The states have no names yet; the numbers are the Wii's too.
void InLevelBaseState::Update(float seconds)
{
    _app.mGameStateMan->Update();
    if (_gd.field_0x84) {
        _gd.field_0x84 = 0;
        OwnerReturnFromState(2);
        _pApp->SetGameState((OVERALL_GAME_STATE)0);
    }
    if (mOwner->mReturnVal)
        mOwner->mReturnVal = 0;
    if (IsFlowRequestPending()) {
        int request = GetFlowRequest();
        if (request == 0xa) { // back to the game
            AcceptFlowRequest();
            DELETE_TARGET(mUI[2])
            DELETE_TARGET(mUI[3])
            DELETE_TARGET(mUI[4])
            DELETE_TARGET(mUI[5])
            DELETE_TARGET(mUI[7])
            field_0x144 = 0;
            RESOURCE_DELREF(mResource);
            DELETE_TARGET(field_0x130)
            DELETE_TARGET(_gd.field_0x64)
            DELETE_TARGET(field_0x134)
            DELETE_TARGET(field_0x138)
            DELETE_TARGET(field_0x13c)
            DELETE_TARGET(field_0x140)
            _gd.mG2DShown = 0;
            if (field_0x14c) {
                field_0x14c = 0;
                if (field_0x150) {
                    if (_gd.mHud)
                        H2DTarget::ReleasePause(true);
                    UISimulatorSupport::play_sound(0xE1327588);
                    field_0x150 = 0;
                }
            }
            InteractorModule::Interactor::InteractorParams params;
            if (!InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1)) {
                if (mInteractorType < 3)
                    params.field_0x0 = mInteractorType;
                else
                    params.field_0x0 = 0;
                params.mPlayer = 0;
                params.mCallback = 0;
                params.mUserData = 0;
                InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
            }
            DELETE_TARGET(_gd.field_0x58)
            if (!_gd.mHudTarget)
                _gd.mHudTarget = NEW_TARGET(0xcc) HUDTarget;
            UIDB::UIDBSetInt("DisableAnalogNavigation", 1);
            if (_gd.mHud && _gd.mHud->field_0x94) {
                _gd.mHud->field_0x94 = 0;
                StartFire();
            }
        } else if (request == 8) { // the wardrobe, a step a frame
            switch (goingToCasStage) {
            case 0:
                field_0x14c = 0;
                field_0x150 = 0;
                DELETE_TARGET(_gd.field_0x64)
                DELETE_TARGET(_gd.mHudTarget)
                GetSimulator()->Pause();
                goingToCasStage++;
                _globals.SetStartStallTimer();
            case 1:
                if (!_globals.mG2D->ServiceG2DShutdown()) {
                    SavePlayerInteractorState();
                    LoadingScreenStateMachine::StartingLoad(CLoadingScreen::TO_CAS);
                    goingToCasStage++;
                    _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 1");
                }
                break;
            case 2:
                if (LoadingScreenStateMachine::IsFadedIn()) {
                    _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 2a");
                    GetNeighborhood()->SaveHouse(Globs::pNghResFile);
                    _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 2b");
                    MUStateMachine::MURequest((MUStateMachine::eMURequest)2);
                    goingToCasStage++;
                    _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 2c");
                }
                break;
            case 3:
                if (MUStateMachine::MUPollForResult((MUStateMachine::eMURequest)2) == 1) {
                    goingToCasStage++;
                    _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 3");
                }
                break;
            case 4:
                GetObjectModule()->KillAllObjects();
                _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 4a");
                GetHouse()->SetFamilyToNull();
                _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 4b");
                _app.mGameStateMan->KillState();
                _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 4c");
            default:
                goingToCasStage = 0;
                AcceptFlowRequest();
                OwnerCallState(0xe);
                break;
            }
            UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
        } else if (request == 0x1a) { // the pause menu
            DELETE_TARGET(_gd.field_0x64)
            if (PAZTarget::FlashScreenReady()) {
                bool fromLiveMode = true;
                switch (m_stateCurrent) {
                case 0xe:
                case 0x1c:
                case 0x26:
                case 0x27:
                case 0x28:
                case 0x29:
                case 0x2b:
                case 0x2c:
                case 0x2e:
                case 0x2f:
                    fromLiveMode = false;
                    break;
                }
                AcceptFlowRequest();
                InteractorModule::Interactor *interactor
                    = InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
                if (interactor)
                    interactor->ResetInputState();
                DELETE_TARGET(_gd.field_0x58)
                DELETE_TARGET(mUI[0])
                DELETE_TARGET(mUI[1])
                DELETE_TARGET(mUI[4])
                DELETE_TARGET(_gd.field_0x68)
                DELETE_TARGET(mUI[6])
                DELETE_TARGET(field_0x134)
                DELETE_TARGET(field_0x138)
                DELETE_TARGET(field_0x13c)
                DELETE_TARGET(field_0x140)
                if (!_gd.field_0x64) {
                    _gd.field_0x64 = NEW_TARGET(0x9c) PAZTarget(fromLiveMode);
                    _gd.mG2DShown = 1;
                }
                if (!field_0x14c) {
                    field_0x14c = 1;
                    if (!field_0x150) {
                        field_0x150 = 1;
                        UISimulatorSupport::play_sound(0x5D6996BB);
                        if (_gd.mHud)
                            H2DTarget::IncPause(true);
                    }
                    mInteractorType
                        = InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractorType(0);
                }
                UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
            }
        } else if (request == 1) {
            AcceptFlowRequest();
            _globals.field_0x4b8 = 0;
            HandleExitToMainMenu();
            UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
        } else if (request == 0x21) {
            AcceptFlowRequest();
            if (!_gd.field_0x58) {
                _gd.field_0x58 = NEW_TARGET(0x1cc) M2MTarget;
                _gd.mG2DShown = 1;
            }
        } else if (request == 0x1b) {
            HandleFlowToIngameDialog();
            DELETE_TARGET(mUI[2])
            mUI[2] = NEW_TARGET(0x1cdc) INGTarget;
            _gd.mG2DShown = 1;
        } else if (request == 0x12) {
            HandleFlowToIngameDialog();
            DELETE_TARGET(mUI[3])
            mUI[3] = NEW_TARGET(0x194) PlazaStoreBakery;
            _gd.mG2DShown = 1;
        } else if (request == 0x13) {
            HandleFlowToIngameDialog();
            DELETE_TARGET(mUI[3])
            mUI[3] = NEW_TARGET(0x194) PlazaStoreToystore;
            _gd.mG2DShown = 1;
        } else if (request == 0x14) {
            HandleFlowToIngameDialog();
            DELETE_TARGET(mUI[3])
            mUI[3] = NEW_TARGET(0x194) PlazaStoreEmporium;
            _gd.mG2DShown = 1;
        } else if (request == 0x15) {
            HandleFlowToIngameDialog();
            DELETE_TARGET(mUI[3])
            mUI[3] = NEW_TARGET(0x194) PlazaStoreSmoothie;
            _gd.mG2DShown = 1;
        } else if (request == 0x16) {
            HandleFlowToIngameDialog();
            DELETE_TARGET(mUI[3])
            mUI[3] = NEW_TARGET(0x194) PlazaStoreIceCream;
            _gd.mG2DShown = 1;
        } else if (request == 0x17) {
            HandleFlowToIngameDialog();
            DELETE_TARGET(mUI[3])
            mUI[3] = NEW_TARGET(0x194) PlazaStoreCoffee;
            _gd.mG2DShown = 1;
        } else if (request == 0xb) {
            if (NV5Target::FlashScreenReady()) {
                HandleFlowToIngameDialog();
                DELETE_TARGET(mUI[4])
                mUI[4] = NEW_TARGET(0x440) NV5Target((NV5_InventoryMode)1);
                _gd.mG2DShown = 1;
            }
        } else if (request == 0xc) {
            if (NV5Target::FlashScreenReady()) {
                HandleFlowToIngameDialog();
                DELETE_TARGET(mUI[4])
                mUI[4] = NEW_TARGET(0x440) NV5Target((NV5_InventoryMode)2);
                _gd.mG2DShown = 1;
            }
        } else if (request == 0xd) {
            if (NV5Target::FlashScreenReady()) {
                HandleFlowToIngameDialog();
                DELETE_TARGET(mUI[4])
                mUI[4] = NEW_TARGET(0x440) NV5Target((NV5_InventoryMode)3);
                _gd.mG2DShown = 1;
            }
        } else if (request == 0xf) {
            HandleFlowToIngameDialog();
            DELETE_TARGET(mUI[5])
            mUI[5] = NEW_TARGET(0xc4) PPCTarget;
            _gd.mG2DShown = 1;
        } else if (request == 0x10) {
            HandleFlowToIngameDialog();
            DELETE_TARGET(mUI[7])
            mUI[7] = NEW_TARGET(0xc8) KNLTarget;
            _gd.mG2DShown = 1;
        } else if (request == 0x19) {
            HandleFlowToIngameDialog();
            DELETE_TARGET(field_0x130)
            field_0x130 = NEW_TARGET(0x1ac) KBXTarget;
            _gd.mG2DShown = 1;
        } else if (request == 0x20) {
            AcceptFlowRequest();
            DELETE_TARGET(_gd.field_0x58)
            DELETE_TARGET(_gd.field_0x68)
            DELETE_TARGET(_gd.field_0x64)
            SetFlowRequest((eGameState)0x1a);
        } else if (request == 0x1c) {
            if (PCTTarget::FlashScreenReady()) {
                AcceptFlowRequest();
                DELETE_TARGET(_gd.field_0x64)
                _gd.field_0x68 = NEW_TARGET(0x34c) PCTTarget((PCTTarget::ePCTMode)0);
                _gd.mG2DShown = 1;
            }
        } else if (request == 0x2b) {
            if (PCTTarget::FlashScreenReady()) {
                AcceptFlowRequest();
                DELETE_TARGET(_gd.field_0x64)
                _gd.field_0x68 = NEW_TARGET(0x34c) PCTTarget((PCTTarget::ePCTMode)1);
                _gd.mG2DShown = 1;
            }
        } else if (request == 0xe) {
            if (NV5Target::FlashScreenReady()) {
                AcceptFlowRequest();
                DELETE_TARGET(_gd.field_0x68)
                DELETE_TARGET(_gd.field_0x64)
                DELETE_TARGET(mUI[4])
                mUI[4] = NEW_TARGET(0x440) NV5Target((NV5_InventoryMode)0);
                _gd.mG2DShown = 1;
            }
        } else if (request == 0x1d) { // a save has ended, or the options were asked for
            DELETE_TARGET(_gd.field_0x68)
            AcceptFlowRequest();
            DELETE_TARGET(_gd.field_0x64)
            if (!mUI[1] && !mUI[6]) {
                mUI[1] = NEW_TARGET(0x288) O2TTarget(request);
                _gd.mG2DShown = 1;
            } else {
                switch (UIDB::UIDBGetInt("MEM_result")) {
                case 1:
                    if (mUI[1])
                        ((O2TTarget *)mUI[1])->OnSaveGameComplete(true);
                    else if (mUI[6])
                        ((SVQTarget *)mUI[6])->OnSaveGameComplete(true);
                    break;
                case 0:
                    if (mUI[1])
                        ((O2TTarget *)mUI[1])->OnSaveGameComplete(false);
                    else if (mUI[6])
                        ((SVQTarget *)mUI[6])->OnSaveGameComplete(false);
                    break;
                default:
                    ((O2TTarget *)mUI[1])->OnSaveGameComplete(false);
                    break;
                }
                DELETE_TARGET(_gd.field_0x58)
            }
        } else if (request == 0x1f) {
            AcceptFlowRequest();
            SetFlowRequest((eGameState)0x21);
            DELETE_TARGET(_gd.field_0x64)
        } else if (request == 0x26) {
            if (PERTarget::FlashScreenReady()) {
                AcceptFlowRequest();
                DELETE_TARGET(_gd.field_0x64)
                _gd.field_0x68 = NEW_TARGET(0x9c) PERTarget;
                _gd.mG2DShown = 1;
            }
        } else if (request == 0x28) {
            AcceptFlowRequest();
            DELETE_TARGET(_gd.field_0x64)
            mUI[6] = NEW_TARGET(0x130) SVQTarget((SVQTarget::SVQMode)0);
            _gd.mG2DShown = 1;
        } else if (request == 0x29) {
            AcceptFlowRequest();
            DELETE_TARGET(_gd.field_0x64)
            mUI[6] = NEW_TARGET(0x130) SVQTarget((SVQTarget::SVQMode)1);
            _gd.mG2DShown = 1;
        } else if (request == 0x27) {
            if (O2TTarget::FlashScreenReady()) {
                AcceptFlowRequest();
                DELETE_TARGET(_gd.field_0x64)
                mUI[1] = NEW_TARGET(0x288) O2TTarget(request);
                _gd.mG2DShown = 1;
            }
        } else if (request == 0x2a) { // saves and leaves
            DELETE_TARGET(mUI[1])
            DELETE_TARGET(_gd.field_0x64)
            AcceptFlowRequest();
            cSimulator *simulator = GetSimulator();
            Neighborhood *hood = GetNeighborhood();
            if (simulator && hood)
                hood->mLastTransitionTime = simulator->GetCurrentGameTime().GetSecondsSinceEpoch();
            _globals.field_0x4b8 = 1;
            GetNeighborhood()->SaveHouse(Globs::pNghResFile);
            Globs::pNghResFile->SaveToMemoryCardCache();
            HandleExitToMainMenu();
            UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
        } else if (request == 0x2c) {
            DELETE_TARGET(_gd.field_0x64)
            DELETE_TARGET(field_0x138)
            if (CLPTarget::FlashScreenReady()) {
                AcceptFlowRequest();
                field_0x134 = NEW_TARGET(0x98) PLNTarget;
                _gd.mG2DShown = 1;
            }
        } else if (request == 0x2e) {
            DELETE_TARGET(_gd.field_0x64)
            AcceptFlowRequest();
            field_0x13c = NEW_TARGET(0x98) COLTarget;
            _gd.mG2DShown = 1;
        } else if (request == 0x2f) {
            DELETE_TARGET(_gd.field_0x64)
            AcceptFlowRequest();
            field_0x140 = NEW_TARGET(0xc0) GOLTarget;
            _gd.mG2DShown = 1;
        } else if (request == 0x2d) {
            DELETE_TARGET(_gd.field_0x64)
            DELETE_TARGET(field_0x134)
            if (PLNTarget::FlashScreenReady()) {
                AcceptFlowRequest();
                field_0x138 = NEW_TARGET(0x98) CLPTarget;
                _gd.mG2DShown = 1;
            }
        }
    } else if (_globals.field_0x4c4) {
        if (m_stateCurrent == 0x1a || m_stateCurrent == 0xd)
            SetFlowRequest((eGameState)0xa);
    }
}

void InLevelBaseState::HandleExitToMainMenu()
{
    DELETE_TARGET(_gd.field_0x64)
    DELETE_TARGET(_gd.mHudTarget)
    DELETE_TARGET(_gd.field_0x58)
    DELETE_TARGET(mUI[1])
    DELETE_TARGET(mUI[6])
    PCTTarget::InitializeStaticData();
    _gd.field_0x8c = 1;
}
