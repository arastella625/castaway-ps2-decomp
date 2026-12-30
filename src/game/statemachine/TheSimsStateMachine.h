#ifndef GAME_STATEMACHINE_THESIMSSTATEMACHINE_H
#define GAME_STATEMACHINE_THESIMSSTATEMACHINE_H

#pragma interface

#include "game/statemachine/StateMachineFlow.h"

class ERC;

// Wii: TheSimsStateMachine, the top state machine of the game, around GameData's per-frame
// work. PS2 vtable 0x4BF5B0; its destructor (0x26F480) calls StateMachineFlow's.
class TheSimsStateMachine : public StateMachineFlow {
public:
    TheSimsStateMachine(int id, int machineId) : StateMachineFlow(id, machineId) {} // inlined on PS2
    virtual ~TheSimsStateMachine();      // 0x26F480
    virtual void Startup();              // 0x26D4A8
    virtual void Shutdown();             // 0x271FB0
    virtual void Update(float seconds);  // 0x272000
    virtual void Draw(ERC *erc);         // 0x272048
};

#endif
