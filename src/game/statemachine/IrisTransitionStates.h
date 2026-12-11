#ifndef GAME_STATEMACHINE_IRISTRANSITIONSTATES_H
#define GAME_STATEMACHINE_IRISTRANSITIONSTATES_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"

// Wii: IrisTransitionInState and IrisTransitionOutState, the loading screen machine's states 2
// and 3. PS2 vtables 0x4BF1C8 and 0x4BF180, which LoadingScreenStateMachine::Startup stores.
class IrisTransitionInState : public StateMachineState {
public:
    IrisTransitionInState(int id) : StateMachineState(id, -1) {}
    virtual ~IrisTransitionInState(); // 0x26F6F8
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float seconds);

    // Wii: the owner's IsLoadComplete as a float (it converts the unsigned flag); inlined.
    float IsLoadComplete();
};

class IrisTransitionOutState : public StateMachineState {
public:
    IrisTransitionOutState(int id) : StateMachineState(id, -1) {}
    virtual ~IrisTransitionOutState(); // 0x26F730
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float seconds);
    virtual void DrawTopmost(ERC *erc);
};

#endif
