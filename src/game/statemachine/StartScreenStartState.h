#ifndef GAME_STATEMACHINE_STARTSCREENSTARTSTATE_H
#define GAME_STATEMACHINE_STARTSCREENSTARTSTATE_H

#pragma interface

#include "game/statemachine/StateMachineFlow.h"

class EResource;

// Wii: StartScreenStartState, the "press start" screen. PS2 vtable 0x4BEBE8; Reset is
// StateMachine's, and the destructor (0x270DC0) is implicit: it only calls ~StateMachineFlow.
// The Wii constructor zeroes the two words after the base.
class StartScreenStartState : public StateMachineFlow {
public:
    EResource *mBackground; // 0x78  Startup takes a reference to shader 0x7F5ABC2D. Name ours.
    EResource *mLogo;       // 0x7c  the localised Sims 2 logo (GameData::GetLocalizedSims2Logo)

    // Inlined on PS2 (TheSimsStartScreenStateMachine::Startup); Wii's constant.
    StartScreenStartState(int id) : StateMachineFlow(id, 0x46535441)
    {
        mBackground = 0;
        mLogo = 0;
    }

    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float seconds); // 0x270F08, not written yet
    virtual void Draw(ERC *erc);        // 0x271220, not written yet
};

#endif
