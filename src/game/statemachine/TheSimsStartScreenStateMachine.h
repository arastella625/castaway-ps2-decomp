#ifndef GAME_STATEMACHINE_THESIMSSTARTSCREENSTATEMACHINE_H
#define GAME_STATEMACHINE_THESIMSSTARTSCREENSTATEMACHINE_H

#pragma interface

#include "game/statemachine/StateMachine.h"

// Wii: StartScreenVars, the start screen's timers; the global s_pVars points to the one
// instance. PS2 inlines Update into the machine's Update.
class StartScreenVars {
public:
    f32 mTime;           // 0x00
    u32 field_0x4;       // 0x04
    f32 mBlinkTime;      // 0x08
    bool mBlinkOn;       // 0x0c  Wii byte; flips every 0.43 seconds
    u32 pad_0x10[7];
    int field_0x2c;      // 0x2c  Wii +0x26, a byte; StartScreenStartState::Startup sets it
    u32 pad_0x30;
    f32 field_0x34;      // 0x34  Wii +0x28; Startup fades the copyright in while it is 0

    void Update(float seconds)
    {
        mBlinkTime += seconds;
        mTime += seconds;
        if (mBlinkTime >= 0.43f) {
            // In this order the scheduler stores the time first, as the game does.
            mBlinkOn = !mBlinkOn;
            mBlinkTime -= 0.43f;
        }
    }
};

extern StartScreenVars *s_pVars; // 0x511318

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
