#include "game/ui/targets/tsc6/TIRTarget.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"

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
