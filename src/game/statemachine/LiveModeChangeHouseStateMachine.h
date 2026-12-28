#ifndef GAME_STATEMACHINE_LIVEMODECHANGEHOUSESTATEMACHINE_H
#define GAME_STATEMACHINE_LIVEMODECHANGEHOUSESTATEMACHINE_H

#pragma interface

#include "game/statemachine/StateMachine.h"

// Wii: LiveModeChangeHouseStateMachine, which runs the ChangeHouse* states when the family
// moves. PS2 vtable 0x4BF060.
class LiveModeChangeHouseStateMachine : public StateMachine {
public:
    // Inlined on PS2 (TheSimsStateMachine::Startup).
    LiveModeChangeHouseStateMachine(int id, int machineId) : StateMachine(id, machineId) {}

    virtual ~LiveModeChangeHouseStateMachine();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
