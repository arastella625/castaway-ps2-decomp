#include "game/statemachine/CreateASimBaseState.h"
#include "common/EGlobal.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EDatasetManager.h"
#include "game/AptViewer.h"
#include "game/BG.h"
#include "game/GameData.h"
#include "game/UIDB.h"
#include "game/animation/QTimer.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/ui/core/OptionsRecon.h"
#include "game/ui/targets/cas/CAFTarget.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"
#include "game/ui/targets/s2c/M2MTarget.h"

// strcpy as a real call: with a literal the compiler would copy it inline.
extern "C" char *CallStrcpy(char *to, const char *from) __asm__("strcpy");

// The screen's dataset by CAS_mode; only the crew's differs.
inline void CreateASimBaseState::GetDatasetName(char *name) const
{
    switch (UIDB::UIDBGetInt("CAS_mode")) {
    case 6:
        CallStrcpy(name, "createacrew");
        break;
    case 0:
    case 1:
    case 3:
        CallStrcpy(name, "createasim");
        break;
    default:
        CallStrcpy(name, "createasim");
        break;
    }
}

// Wii: StateMachineState::Update first. The stages load the screen on the background thread. After
// that the flow request says what to do: 3 opens a screen, 2, 4 and 5 leave, 7 and 10 come back
// from a save (MEM_result is 1 when it went well), and 0x21 opens the save screen.
void CreateASimBaseState::Update(float seconds)
{
    int result = GetStateMachine()->GetReturnVal();
    if (result) {
        OwnerResetReturnVal();
        if (result == 2)
            field_0x80 = 1;
        return;
    }
    if (field_0x78) {
        bool done = false;
        QTimer timer;
        int stage = GetStage();
        _gd.StageStartFrame();
        switch (stage) {
        case 0: {
            ERShader::SetDefaultShaderState(1);
            char name[0x20];
            GetDatasetName(name);
            _datasetman.AddRefAsyncIfNotLoaded(name);
            NextStage();
            _globals.TraceStallTimer("CreateASimBaseState::Update - m_bWaitingForBG stage 0");
            break;
        }
        case 1: {
            char name[0x20];
            GetDatasetName(name);
            if (!_datasetman.GetRef(name))
                break;
            _globals.TraceStallTimer("CreateASimBaseState::Update - m_bWaitingForBG stage 1a");
            _datasetman.EResourceManager::DelRef(name, 1);
            NextStage();
            _globals.TraceStallTimer("CreateASimBaseState::Update - m_bWaitingForBG stage 1b");
            // fall through
        }
        case 2:
            if (BGCall_IsComplete()) {
                BGCall_CASTargetInit(false);
                NextStage();
                _globals.TraceStallTimer("CreateASimBaseState::Update - m_bWaitingForBG stage 2");
            }
            break;
        case 3:
            if (!BGCall_IsComplete())
                break;
            if (_gd.mCAFTarget)
                _gd.mCAFTarget->LoadInitialScreen();
            else if (_gd.field_0x48)
                _gd.field_0x48->GotoInitialScreen();
            NextStage();
            _globals.TraceStallTimer("CreateASimBaseState::Update - m_bWaitingForBG stage 2a");
            // fall through
        case 4:
            Globs::pNghResFile->FlushAllHouseContents();
            NextStage();
            _globals.TraceStallTimer("CreateASimBaseState::Update - m_bWaitingForBG stage 3");
            break;
        case 5:
            NextStage();
            break;
        case 6:
            NextStage();
            break;
        case 7:
            NextStage();
            break;
        default:
            field_0x78 = 0;
            done = true;
            break;
        }
        _gd.StageEndFrame("CreateASimBaseState::Update()", stage, GetStage());
        if (done) {
            _globals.TraceStallTimer("CreateASimBaseState::Update - bDone 0");
            _gd.StageEnd("CreateASimBaseState::Update()", "CASNew", false);
            _globals.SetUIUpdateEnable(1);
            _globals.SetUIDrawEnable(1);
            LoadingScreenStateMachine::LoadFinishing();
            _globals.TraceStallTimer("CreateASimBaseState::Update - bDone 1");
        }
        return;
    }
    if (field_0x7c) {
        if (LoadingScreenStateMachine::IsFadedIn()) {
            field_0x7c = 0;
            if (_gd.field_0x8c) {
                _gd.field_0x8c = 0;
                _gd.field_0x90 = 1;
            }
        }
        return;
    }
    if (_gd.field_0x8c) {
        field_0x7c = 1;
        _globals.mAptViewer->SetUseButtonFilters(false);
        _globals.field_0x4a0 = 0;
        field_0x84 = 1;
    }
    if (IsFlowRequestPending()) {
        if (GetFlowRequest() == 7) {
            switch (UIDB::UIDBGetInt("MEM_result")) {
            case 1:
                _gd.mCAFTarget->PlayClosingSequence();
                if (_gd.mCAFTarget->IsClosingSequenceComplete()) {
                    AcceptFlowRequest();
                    SetFlowRequest((eGameState)0xa);
                }
                break;
            case 0:
                if (_gd.field_0x48)
                    _gd.field_0x48->GobackAndRestore();
                else if (_gd.mCAFTarget)
                    _gd.mCAFTarget->ResetToCAFMainMode();
                delete _gd.field_0x58;
                _gd.field_0x58 = 0;
                break;
            }
        }
        if (GetFlowRequest() == 0xa) {
            switch (UIDB::UIDBGetInt("MEM_result")) {
            case 1:
                if (_gd.mCAFTarget) {
                    _gd.mCAFTarget->Shutdown();
                    if (_gd.mCAFTarget->IsShutdown()) {
                        AcceptFlowRequest();
                        delete _gd.mCAFTarget;
                        _gd.mCAFTarget = 0;
                        delete _gd.field_0x58;
                        _gd.field_0x58 = 0;
                        _globals.mOptionsRecon->field_0x10 = 0;
                        field_0x80 = 1;
                    }
                } else {
                    _gd.field_0x48->Shutdown();
                    if (_gd.field_0x48->IsShutdown()) {
                        AcceptFlowRequest();
                        delete _gd.field_0x48;
                        _gd.field_0x48 = 0;
                        delete _gd.field_0x58;
                        _gd.field_0x58 = 0;
                        _globals.mOptionsRecon->field_0x10 = 0;
                        field_0x80 = 1;
                    }
                }
                break;
            case 0:
                if (_gd.field_0x48)
                    _gd.field_0x48->GobackAndRestore();
                else if (_gd.mCAFTarget)
                    _gd.mCAFTarget->ResetToCAFMainMode();
                AcceptFlowRequest();
                delete _gd.field_0x58;
                _gd.field_0x58 = 0;
                break;
            }
        } else if (GetFlowRequest() == 3) {
            AcceptFlowRequest();
            int mode = UIDB::UIDBGetInt("CAS_mode");
            _gd.PrepCreateAFamilyData(_globals.field_0x470);
            switch (mode) {
            case 6:
                _gd.mCAFTarget = new CAFTarget(false);
                break;
            case 0:
            case 1:
            case 3:
                _gd.field_0x48 = new CASTargetTSC6(false);
                break;
            }
        } else if (GetFlowRequest() == 4) {
            OnBackOut();
        } else if (GetFlowRequest() == 5) {
            OnBackOut();
        } else if (GetFlowRequest() == 2) {
            if (_gd.mCAFTarget) {
                _gd.mCAFTarget->Shutdown();
                if (_gd.mCAFTarget->IsShutdown()) {
                    AcceptFlowRequest();
                    delete _gd.mCAFTarget;
                    _gd.mCAFTarget = 0;
                    delete _gd.field_0x58;
                    _gd.field_0x58 = 0;
                    field_0x84 = 1;
                }
            } else {
                _gd.field_0x48->Shutdown();
                if (_gd.field_0x48->IsShutdown()) {
                    AcceptFlowRequest();
                    delete _gd.field_0x48;
                    _gd.field_0x48 = 0;
                    delete _gd.field_0x58;
                    _gd.field_0x58 = 0;
                    field_0x84 = 1;
                }
            }
        } else if (GetFlowRequest() == 0x21) {
            AcceptFlowRequest();
            if (!_gd.field_0x58) {
                UIDB::UIDBSetInt("MEM_source", 2);
                // The screen's full size; M2MTarget declares its first 0x1C4 bytes.
                _gd.field_0x58 = new (operator new(0x1cc)) M2MTarget;
            }
        }
    }
}
