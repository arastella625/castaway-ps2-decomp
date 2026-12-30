#ifndef GAME_STATEMACHINE_STATEMACHINE_H
#define GAME_STATEMACHINE_STATEMACHINE_H

// The vtables stay external, so the rebuild links to the game's copies.
#pragma interface

#include "common/types.h"
#include "common/eastl.h"
#include "game/statemachine/StateMachineState.h"

class StateMachineManager;

// Wii: StateMachineStatus, which state a machine is in, which comes next and the timers.
// No vptr, so the offsets are the Wii's. The PS2 build has no ClearBaseCallFlag /
// CheckBaseCallFlag pairs around the virtual calls.
class StateMachineStatus {
public:
    StateMachineState *mCurState;      // 0x00  Wii GetCurState
    StateMachineState *mNextState;     // 0x04  Wii SetNextState
    StateMachineState *mLastState;     // 0x08  SetState keeps the state it leaves here
    StateMachineState *mCallingState;  // 0x0c  Wii SetCallingState
    float mSecondsBeforeNextState;     // 0x10
    float mSecondsInCurState;          // 0x14  Wii GetSecondsInCurState

    StateMachineStatus()
        : mCurState(0), mNextState(0), mLastState(0), mCallingState(0),
          mSecondsBeforeNextState(0.0f), mSecondsInCurState(0.0f)
    {
    }
    // Declared, as on Wii: PopStatus's delete tests the pointer only because of it.
    ~StateMachineStatus() {}

    void StatusReset();
    void SetState(StateMachineState *state);
    void AddToSecondsBeforeNextState(float seconds);
    void AddToSecondsInCurState(float seconds);
    void ShutdownCurState();
    void UpdateCurState(float seconds);
    void DrawCurState(ERC *erc);
    void DrawTopmostCurState(ERC *erc);

    void SetNextState(StateMachineState *state, float seconds)
    {
        mNextState = state;
        mSecondsBeforeNextState = seconds;
    }
    void SetCallingState(StateMachineState *state) { mCallingState = state; }
    StateMachineState *GetCurState() const { return mCurState; }
    float GetSecondsInCurState() const { return mSecondsInCurState; }
};

// Wii: StateMachine, a state that runs other states. Fields after the base keep the Wii's
// offsets because the base is 0x1C bytes on both (vptr first on Wii, last on PS2). Where the
// Wii has a bool, PS2 reads and writes a word (ReturnFromState, Draw), so they are ints here.
// PS2 vtable 0x4BF6E0: its destructor stores it.
class StateMachine : public StateMachineState {
public:
    int mMachineId;                    // 0x1c  Wii GetMachineId
    StateMachineManager *mManager;     // 0x20  Wii AddMachine stores it
    int mPausedUpdate;                 // 0x24  Wii IsPausedUpdate, PauseUpdate
    float mFrameDeltaTime;             // 0x28  Wii GetFrameDeltaTime
    eastl::vector<StateMachineState *, eastl::allocator> mStates;  // 0x2c
    StateMachineStatus mStatus;        // 0x3c
    eastl::stack<StateMachineStatus *, eastl::vector<StateMachineStatus *, eastl::allocator> >
        mStatusStack;                  // 0x54
    StateMachineState *mCallState;     // 0x64  CallState sets it, Update enters it
    int mReturning;                    // 0x68  ReturnFromState sets it
    int mReturnValuePending;           // 0x6c
    int mReturnVal;                    // 0x70  Wii GetReturnVal, ResetReturnVal
    int mEnabled;                      // 0x74  Wii IsEnabled, Enable, Disable

    // Declared only, for the subclasses with no constructor written yet.
    StateMachine();
    // Inlined on PS2, in StateMachineFlow's and the other machines' constructors.
    StateMachine(int id, int machineId)
        : StateMachineState(id, -1), mMachineId(machineId), mManager(0), mPausedUpdate(0), mFrameDeltaTime(0.0f),
          mStates(eastl::allocator()), mStatusStack(eastl::allocator())
    {
        mCallState = 0;
        mReturning = 0;
        mReturnValuePending = 0;
        mReturnVal = 0;
        mEnabled = 1;
    }

    // Inline: the destructors of StateMachineFlow (0x26B728), MUStateMachine and the others
    // repeat this body (the two vectors) instead of calling it. Its own copy is 0x26EB40.
    virtual ~StateMachine() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);  // 0x264268
    virtual void Draw(ERC *a);
    virtual void DrawTopmost(ERC *a);

    void SetNextState(int id, float seconds);
    // Wii: a function; inlined on PS2 (TheSimsMaxisLogoState::Update).
    float GetTimeInState() const { return mStatus.GetSecondsInCurState(); }
    void CallState(int id);
    void ReturnFromState(int value);
    StateMachineState *FindStateById(int id);
    StateMachineState *FindState(const StateMachineState *state);
    // Inlined on PS2 (TheSimsStartScreenStateMachine::Startup). The vector's push_back takes
    // the parameter by reference, which keeps it in a stack slot.
    void AddState(StateMachineState *state)
    {
        if (!FindState(state)) {
            mStates.push_back(state);
            state->mOwner = this;
        }
    }
    void SetState(StateMachineState *state);
    void PushStatus();
    void PopStatus();
    void DeleteAllStates();  // 0x264408, parked (one alignment nop)

    int IsEnabled() const { return mEnabled; }
    // Wii: GetCurStateId, inlined on PS2 (LoadingScreenStateMachine::IsIrisTransitionInComplete).
    int GetCurStateId() const
    {
        StateMachineState *state = mStatus.GetCurState();
        return state ? state->GetStateId() : -1;
    }
    int GetReturnVal() const { return mReturnVal; }
    void ResetReturnVal() { mReturnVal = 0; }
    // Wii: GetMachineId, PauseUpdate and UnpauseUpdate, inlined on PS2
    // (MUStatesProcessRequests::Update).
    int GetMachineId() const { return mMachineId; }
    void PauseUpdate() { mPausedUpdate = 1; }
    void UnpauseUpdate() { mPausedUpdate = 0; }
};

// Wii: OwnerSetNextState, OwnerCallState, OwnerReturnFromState and GetStateMachine, all
// inlined on PS2 (a load of mOwner, then the call).
inline StateMachine *StateMachineState::GetStateMachine() { return mOwner; }
inline void StateMachineState::OwnerSetNextState(int id, float seconds) { mOwner->SetNextState(id, seconds); }
inline void StateMachineState::OwnerCallState(int id) { mOwner->CallState(id); }
inline void StateMachineState::OwnerReturnFromState(int value) { mOwner->ReturnFromState(value); }
inline void StateMachineState::OwnerResetReturnVal() { mOwner->ResetReturnVal(); }

// Wii: StateMachineManager, the list of running machines. One instance, made by Startup.
class StateMachineManager {
public:
    eastl::vector<StateMachine *, eastl::allocator> mMachines; // 0x00

    // The allocator is a temporary, as on Wii: it takes the stack slot Startup reserves.
    StateMachineManager() : mMachines(eastl::allocator()) {}
    StateMachine *FindMachine(const StateMachine *machine);
    // Wii: GetManager and FindMachineById, inlined on PS2 (MUStatesProcessRequests::Update).
    static StateMachineManager *GetManager() { return s_pStateMachineManager; }
    StateMachine *FindMachineById(int id)
    {
        for (StateMachine **it = mMachines.begin(); it != mMachines.end(); ++it) {
            StateMachine *machine = *it;
            if (machine->GetMachineId() == id)
                return machine;
        }
        return 0;
    }
    // Wii: a function; inlined on PS2 (Shutdown). The machines themselves stay.
    void RemoveAllMachines()
    {
        (eastl::vector<StateMachine *, eastl::allocator>(eastl::allocator(""))).swap(mMachines);
    }
    // Wii: a function; inlined on PS2 (ESimsApp::initContinue). A machine already there is left
    // alone.
    StateMachine *AddMachine(StateMachine *machine)
    {
        if (machine && s_pStateMachineManager && !s_pStateMachineManager->FindMachine(machine)) {
            s_pStateMachineManager->mMachines.push_back(machine);
            machine->mManager = this;
            machine->Startup();
        }
        return machine;
    }
    static void Startup();
    static void Shutdown(); // 0x264500
    static void UpdateMachines(float seconds);
    static void DrawMachines(ERC *erc);
    static void DrawTopmostMachines(ERC *erc);

    static StateMachineManager *s_pStateMachineManager;
};

#endif
