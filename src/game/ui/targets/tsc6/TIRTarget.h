#ifndef GAME_UI_TARGETS_TSC6_TIRTARGET_H
#define GAME_UI_TARGETS_TSC6_TIRTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"

// Wii: TIRTarget, the screen transition movie. PS2 vtable 0x4D61B8: the destructor stores it;
// GetLocalizable, Update and Draw are UIObjectBase's. The fields are only the ones the
// functions decompiled so far touch. The Wii's
// bytes at 0xBC to 0xC0 are words here. The names are ours, from the movie variables that
// SetVariable takes.
class TIRTarget : public UIObjectBase {
public:
    UIReflow mReflow;     // 0x88  Wii +0xA4
    int mTransInDone;     // 0xa0  TIR_TransInDone
    int mTransOutDone;    // 0xa4  TIR_TransOutDone
    int mTransInProgress; // 0xa8  TIR_TransInProgress
    int mLoaded;          // 0xac  TIR_Loaded
    int mTransitioning;   // 0xb0  set by TransitionIn and Out, cleared when either is done

    TIRTarget(); // 0x2F7380
    virtual ~TIRTarget(); // 0x2F7848
    virtual void SetVariable(const char *name, const char *value);
    virtual int GetVariable(const char *name); // a char *
    int IsLoaded(); // 0x2FBB60
    // Wii keeps these as functions; PS2 inlines them in LoadingScreenStateMachine's.
    int IsTransitionInDone() const { return mTransInDone; }
    int IsTransitionOutDone() const { return mTransOutDone; }
    int IsInTransition() const { return mTransInProgress; }
    void TransitionIn();
    void TransitionOut();
};

#endif
