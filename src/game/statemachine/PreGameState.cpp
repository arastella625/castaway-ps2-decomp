#include "game/statemachine/PreGameState.h"
#include "game/GameData.h"
#include "game/UIDB.h"
#include "game/BG.h"
#include "game/animation/QTimer.h"
#include "common/EGlobal.h"

PreGameState::~PreGameState()
{
}

// Wii calls SetGameState(3), the empty StateMachineState::Reset and SetStage(0); PS2 inlines
// the setters and drops the call.
void PreGameState::Reset()
{
    _gd.mGameState = 3;
    UIDB::UIDBSetInt("PlayerNumber", 0);
    field_0x1c = 0;
    SetStage(0);
    _gd.StageInitTiming(0, 3);
}

// Wii: StateMachineState::Update first. Stage 0 sets the author cheats, stage 1 starts the
// default neighbourhood loading in the background, stage 2 waits for it.
void PreGameState::Update(float seconds)
{
    bool done = false;
    QTimer timer;
    int stage = GetStage();
    _gd.StageStartFrame();
    switch (stage) {
    case 0:
        _globals.field_0x170[0] = 0;
        _globals.field_0x170[1] = 0;
        if (_gd.field_0x74) {
            _globals.field_0x470 = 1;
            if (_gd.IsAuthorMode())
                _globals.SetAuthorModeCheats();
        }
        NextStage();
        break;
    case 1:
        if (_gd.field_0x74)
            BGCall_LoadDefaultNeighborhood();
        NextStage();
        break;
    case 2:
        if (BGCall_IsComplete())
            NextStage();
        break;
    default:
        OwnerSetNextState(12, 0.0f);
        done = true;
        break;
    }
    _gd.StageEndFrame("PreGameState::Update()", stage, GetStage());
    if (done) {
        if (_gd.field_0x74)
            _gd.StageEnd("PreGameState::Update()", "PreGameContinue", false);
        else
            _gd.StageEnd("PreGameState::Update()", "PreGameNew", false);
    }
}
