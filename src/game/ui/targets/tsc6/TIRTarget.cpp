#include "game/ui/targets/tsc6/TIRTarget.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIScreenManager.h"

// An array, not a literal: g++ expands strcpy of a string literal inline, and the game calls
// strcpy. CELTarget and TIRTarget share one copy (0x4D4990), this file's TutorialGUIManager its
// own (0x4CFCB8): a static of each unity file in the original.
static const char sLoaded[] = "loaded";

// The movie reports its progress through these four.
void TIRTarget::SetVariable(const char *name, const char *value)
{
    if (UIObjectBase::varcmp("TIR_TransInDone", name)) {
        mTransInDone = 1;
        mTransInProgress = 0;
        mTransitioning = 0;
    } else if (UIObjectBase::varcmp("TIR_TransOutDone", name)) {
        mTransOutDone = 1;
        mTransInProgress = 0;
        mTransitioning = 0;
    } else if (UIObjectBase::varcmp("TIR_TransInProgress", name)) {
        mTransInProgress = 1;
    } else if (UIObjectBase::varcmp("TIR_Loaded", name)) {
        mLoaded = 1;
    }
}

// TIR_exists tells the movie the target is loaded.
int TIRTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("TIR_exists", name))
        strcpy(value, sLoaded);
    strlen(value);
    return (int)value;
}

// Unloads the screen (0x50) only if it is loaded and not already on its way out.
TIRTarget::~TIRTarget()
{
    UIScreenManager *manager = _globals.mScreenManager;
    if (manager->IsScreenManaged((UIScreenID)0x50) &&
        !manager->IsUIScreenMarkedForUnloading((UIScreenID)0x50))
        manager->UnloadUIScreen((UIScreenID)0x50);
    UIObjectBaseClean();
}

void TIRTarget::TransitionIn()
{
    if (mTransitioning == 0) {
        _globals.mAptViewer->NewCallFunction("tirTransitionIn", 0, 0, 0);
        mTransInDone = 0;
        mTransitioning = 1;
    }
}

void TIRTarget::TransitionOut()
{
    if (mTransitioning == 0) {
        _globals.mAptViewer->NewCallFunction("tirTransitionOut", 0, 0, 0);
        mTransOutDone = 0;
        mTransitioning = 1;
    }
}

int TIRTarget::IsLoaded()
{
    return mLoaded;
}

TIRTarget::TIRTarget() : mTransInDone(0), mTransOutDone(0), mTransInProgress(0), mLoaded(0), mTransitioning(0)
{
    UI_OBJECT_FUNCTORS(TIRTarget);
    mBankName = "TIRTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("TIR_exists");
    InstallSetVariableCommand("TIR_TransInDone");
    InstallSetVariableCommand("TIR_TransOutDone");
    InstallSetVariableCommand("TIR_Loaded");
    InstallSetVariableCommand("TIR_TransInProgress");
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x50);
}
