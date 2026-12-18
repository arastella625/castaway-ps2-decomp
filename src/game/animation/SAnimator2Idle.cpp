#include "game/animation/LowMotiveAnim.h"

#include "game/simulator/core2/cXPerson.h"

// Starts loading the idle for the motive that is low, and returns it; 0 when the motive has
// none.
const AnimRef *SAnimator2::LoadOptionalIdleAnim(bool &mirrored)
{
    const AnimRef *ref;
    StdAnimIdx index;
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
    default:
        return 0;
    }
    GetStdAnimRef(mPerson, index, ref, mirrored);
    SetPendingLowMotiveAnimInline(ref);
    return ref;
}
