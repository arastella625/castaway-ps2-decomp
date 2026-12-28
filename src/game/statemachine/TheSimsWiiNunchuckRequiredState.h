#ifndef GAME_STATEMACHINE_THESIMSWIINUNCHUCKREQUIREDSTATE_H
#define GAME_STATEMACHINE_THESIMSWIINUNCHUCKREQUIREDSTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"
#include "game/statemachine/StateMachine.h"
#include "game/cas/Fader.h"

class Wrapper;
class WrapperPaneBase;

// Wii: TheSimsWiiNunchuckRequiredState. PS2 vtable 0x4BF4D8; the slots it overrides are the virtuals declared here.
// The destructor is written out: its only code is the base vtable store and the delete.
class TheSimsWiiNunchuckRequiredState : public StateMachineState {
public:
    Wrapper * mWrapper;          // 0x1c  the movie; Shutdown shuts it down and deletes it
    WrapperPaneBase * mPane;     // 0x20  Reset shows its buttons
    Fader mFader;                // 0x24
    u32 mShaderOn;               // 0x34  the pane's background shaders, which Update alternates
    u32 mShaderOff;              // 0x38

    // Inlined on PS2 (TheSimsStateMachine::Startup).
    TheSimsWiiNunchuckRequiredState() : StateMachineState(1, -1), mWrapper(0), mPane(0), mShaderOn(0), mShaderOff(0) {}

    virtual ~TheSimsWiiNunchuckRequiredState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
