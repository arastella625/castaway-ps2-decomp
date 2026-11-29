#ifndef GAME_STATEMACHINE_THESIMSSTARTSCREENSTATEMACHINE_H
#define GAME_STATEMACHINE_THESIMSSTARTSCREENSTATEMACHINE_H

#pragma interface

#include "game/statemachine/StateMachine.h"

// Wii: TheSimsStartScreenStateMachine. PS2 vtable 0x4BEC30.
class TheSimsStartScreenStateMachine : public StateMachine {
public:
    virtual ~TheSimsStartScreenStateMachine();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
};

#endif
