#ifndef GAME_STATEMACHINE_LIVEMODEINITSTATE_H
#define GAME_STATEMACHINE_LIVEMODEINITSTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: LiveModeInitState. PS2 vtable 0x4BF0A8; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class LiveModeInitState : public StateMachineState {
public:
    int field_0x1c; // 0x1c  Wii +0x1c, the first word after the base; Reset clears it

    // Inlined on PS2 (TheSimsStateMachine::Startup).
    LiveModeInitState(int id) : StateMachineState(id, -1) { field_0x1c = 0; }

    virtual ~LiveModeInitState();
    // Wii: drops the dataset reference in +0x1c, asynchronously, and clears it.
    void DatasetFinishAddRefAsync();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
