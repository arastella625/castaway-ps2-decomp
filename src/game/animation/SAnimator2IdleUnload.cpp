#include "game/animation/LowMotiveAnim.h"

#include "game/simulator/core2/cXPerson.h"

// Drops the low motive's idle. The original works out which clip it is and asks for it again
// first, which only matters when a different one is pending.
void SAnimator2::UnloadOptionalIdleAnim()
{
    const AnimRef *ref;
    bool mirrored = false;
    int index = -1;
    if (mAnimFlags & 0x100000) {
        switch (mIdleMotive) {
        case 5:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3c);
            break;
        case 9:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3a);
            break;
        case 7:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3e);
            break;
        case 8:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3f);
            break;
        case 14:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x40);
            break;
        case 15:
            index = GetLocomotionAnimIndex((StdAnimIdx)0x3d);
            break;
        }
        if (index != -1) {
            GetStdAnimRef(mPerson, (StdAnimIdx)index, ref, mirrored);
            SetPendingLowMotiveAnimInline(ref);
        }
        ClearLowMotivePendingAnimInline();
    }
    mIdleMotive = 0;
}
