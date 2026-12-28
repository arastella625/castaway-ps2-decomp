#ifndef GAME_STATEMACHINE_THESIMSMAXISLOGOSTATE_H
#define GAME_STATEMACHINE_THESIMSMAXISLOGOSTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"
#include "game/cas/Fader.h"

class Wrapper;
class WrapperPaneBase;

// Wii: TheSimsMaxisLogoState. PS2 vtable 0x4BF400; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class TheSimsMaxisLogoState : public StateMachineState {
public:
    Wrapper * mWrapper;          // 0x1c  the movie; Shutdown shuts it down and deletes it
    WrapperPaneBase * mPane;     // 0x20  the logo's text pane
    Fader mFader;                // 0x24

    // Inlined on PS2 (TheSimsStateMachine::Startup).
    TheSimsMaxisLogoState() : StateMachineState(5, -1), mWrapper(0), mPane(0) {}

    virtual ~TheSimsMaxisLogoState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
