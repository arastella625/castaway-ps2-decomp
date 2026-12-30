#ifndef APTFILESAVEDINPUTSTATE_H
#define APTFILESAVEDINPUTSTATE_H

#include "EAStringC.h"

// Wii: AptFileSavedInputState, a file and how far it and the saved inputs have come.
struct AptFileSavedInputState {
    // Wii: AptFileSavedInputState::State. Names ours.
    enum State {
        kNone,
        kExpected,  // the inputs have reached its checkpoint and it is still loading
        kLoaded,    // it has loaded before the inputs reached its checkpoint
        kReached,   // both have happened: it can be linked
        kLinked     // CanContinueSavedInputs waits for this; nothing sets it
    };

    EAStringC mName; // 0x0
    State mState;    // 0x4

    AptFileSavedInputState() : mState(kNone) {}
    AptFileSavedInputState(const EAStringC &name, State state) : mName(name), mState(state) {}

    const EAStringC &GetName() const { return mName; }
    State GetState() const { return mState; }
    void SetState(State state) { mState = state; }
};

#endif
