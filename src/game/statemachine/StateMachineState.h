#ifndef GAME_STATEMACHINE_STATEMACHINESTATE_H
#define GAME_STATEMACHINE_STATEMACHINESTATE_H

// The vtables stay external, so the rebuild links to the game's copies.
#pragma interface

#include "common/types.h"

class ERC;
class StateMachine;

// Wii: StateMachineState, the base of every game state and of StateMachine itself. The class
// has no base, so the vptr is its last member on PS2 (0x18) and its first on Wii: PS2 offset =
// Wii offset - 4. Fields from the Wii constructor __ct__17StateMachineStateFii and accessors.
// PS2 vtable 0x4BF728: the destructor stores it, and the slots are in config/vtables.txt.
class StateMachineState {
public:
    int mStateId;          // 0x00  Wii GetStateId; first constructor argument
    int mParam;            // 0x04  second constructor argument
    StateMachine *mOwner;  // 0x08  Wii GetStateMachine; the Owner* calls go through it
    int mStage;            // 0x0c  Wii GetStage, SetStage, NextStage; starts at -1
    u32 mBaseCallFlags;    // 0x10  Wii ClearBaseCallFlag / CheckBaseCallFlag (debug only)
    int mUpdateOnEnter;    // 0x14  starts at 1; StateMachine::Update tests it after a change
    // vptr                   0x18

    // Declared only, for the subclasses with no constructor written yet.
    StateMachineState();
    // Inlined on PS2, with each state's own constructor (MUStateMachine::Startup).
    StateMachineState(int id, int param)
        : mStateId(id), mParam(param), mOwner(0), mStage(-1), mBaseCallFlags(0), mUpdateOnEnter(1)
    {
    }

    // Inline: every state's destructor ends with this vtable store and no call. The
    // out-of-line copy (0x26EAD8) comes out with the vtable, in StateMachineState.cpp.
    virtual ~StateMachineState() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *a);
    virtual void DrawTopmost(ERC *a);

    // Wii's name; EnableValidateHeapCheck sets 1 and EnableAutoTestLog 2, both inlined on PS2.
    // Returns the flags from before.
    u32 SetFlag(u32 flag); // 0x343398
    int GetStateId() const { return mStateId; }
    // Wii: SetStage, inlined on PS2 (CreateASimBaseState::Reset).
    void SetStage(int stage) { mStage = stage; }
    int GetStage() const { return mStage; }
    void NextStage(int count = 1) { mStage += count; }
    // Defined in StateMachine.h, which has the owner's class.
    StateMachine *GetStateMachine();
    void OwnerSetNextState(int id, float seconds);
    void OwnerCallState(int id);
    void OwnerReturnFromState(int value);
    void OwnerResetReturnVal();
};

#endif
