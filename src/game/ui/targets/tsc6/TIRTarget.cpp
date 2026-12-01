#include "game/ui/targets/tsc6/TIRTarget.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"

// An array, not a literal: g++ expands strcpy of a string literal inline, and the game calls
// strcpy. CELTarget and TIRTarget share one copy (0x4D4990), this file's TutorialGUIManager its
// own (0x4CFCB8): a static of each unity file in the original.
static const char sLoaded[] = "loaded";

// TIR_exists tells the movie the target is loaded.
char *TIRTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (UIObjectBase::varcmp("TIR_exists", name))
        strcpy(value, sLoaded);
    strlen(value);
    return value;
}

void TIRTarget::TransitionIn()
{
    if (mTransitioning == 0) {
        _globals.mAptViewer->NewCallFunction("tirTransitionIn", 0, 0, 0);
        field_0xa0 = 0;
        mTransitioning = 1;
    }
}

void TIRTarget::TransitionOut()
{
    if (mTransitioning == 0) {
        _globals.mAptViewer->NewCallFunction("tirTransitionOut", 0, 0, 0);
        field_0xa4 = 0;
        mTransitioning = 1;
    }
}
