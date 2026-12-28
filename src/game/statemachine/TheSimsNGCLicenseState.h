#ifndef GAME_STATEMACHINE_THESIMSNGCLICENSESTATE_H
#define GAME_STATEMACHINE_THESIMSNGCLICENSESTATE_H

#pragma interface

#include "game/statemachine/StateMachineState.h"

class ERFont;

// Wii: TheSimsNGCLicenseState, a line of text that fades in and out over black. PS2 vtable
// 0x4BF520; the slots it overrides are the virtuals declared here. On PS2 Startup only asks for
// the next state, so the text stays empty.
class TheSimsNGCLicenseState : public StateMachineState {
public:
    ERFont *mFont;   // 0x1c
    u16 mText[0x16]; // 0x20  Wii's Startup writes the text here, a character at a time
    f32 mAlpha;      // 0x4c  names ours, all three

    // Inlined on PS2 (TheSimsStateMachine::Startup).
    TheSimsNGCLicenseState() : StateMachineState(0, -1)
    {
        mFont = 0;
        mAlpha = 0.0f;
        mText[0] = 0;
    }

    virtual ~TheSimsNGCLicenseState();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);
};

#endif
